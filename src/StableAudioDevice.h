// Groovebox — OFAD — AGPL-3.0-or-later
#pragma once
/*  5 déc. 2026 (1.5.0, Android) : sortie audio « Stable » pour les téléphones modestes.

    La sortie de JUCE sur Android (Oboe) ouvre toujours un flux « faible latence » : le téléphone demande
    le son en tout petits blocs (souvent 1 ms) avec une réserve très courte, et la moindre pointe de calcul
    fait craquer un petit processeur. JUCE ne propose pas d'autre sortie quand Oboe est présent (la sortie
    Java d'Android est alors retirée), d'où cette sortie à part, sur Oboe directement :
      - performance « aucune » et partage avec le système (chemin normal d'Android, pas le chemin rapide) ;
      - blocs de 1024 images demandés au rappel (Oboe regroupe pour nous) ;
      - réserve la plus grande permise par le flux.
    Micro : flux d'entrée lu sans attente dans le même rappel (silence s'il manque des images).
    Si le flux est perdu (casque débranché…), il est rouvert depuis le fil des messages. */

#if JUCE_ANDROID
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_devices/native/oboe/include/oboe/Oboe.h>
#include <vector>
#include <memory>
#include <array>
#include <atomic>

namespace grv
{
class StableOboeDevice final : public juce::AudioIODevice, private oboe::AudioStreamDataCallback, private oboe::AudioStreamErrorCallback
{
public:
    static constexpr int framesPerBlock = 1024;
    static constexpr int maxFrames = 8192;

    explicit StableOboeDevice (const juce::String& name) : juce::AudioIODevice (name, typeName()) {}
    ~StableOboeDevice() override { *aliveFlag = false; close(); }

    static juce::String typeName() { return "Stable (Android)"; }

    juce::StringArray getOutputChannelNames() override { return { "Gauche", "Droite" }; }
    juce::StringArray getInputChannelNames() override { return { "Entrée 1", "Entrée 2" }; }
    juce::Array<double> getAvailableSampleRates() override { return { 48000.0, 44100.0 }; }
    juce::Array<int> getAvailableBufferSizes() override { return { framesPerBlock }; }
    int getDefaultBufferSize() override { return framesPerBlock; }

    juce::String open (const juce::BigInteger& inputs, const juce::BigInteger& outputs, double rate, int) override
    {
        close();
        lastError.clear();
        wantedInputs = inputs; wantedOutputs = outputs; wantedRate = rate;
        if (! openStreams())
        {
            closeStreams();
            if (lastError.isEmpty()) lastError = "Sortie stable impossible à ouvrir";
            return lastError;
        }
        opened = true;
        return {};
    }

    void close() override
    {
        stop();
        closeStreams();
        opened = false;
    }

    bool isOpen() override { return opened; }

    void start (juce::AudioIODeviceCallback* cb) override
    {
        if (! opened || cb == nullptr) return;
        if (callback.load() == cb && playing) return;
        stop();
        cb->audioDeviceAboutToStart (this);
        { const juce::ScopedLock sl (cbLock); callback.store (cb); }
        if (in != nullptr) in->requestStart();
        if (out != nullptr && out->requestStart() == oboe::Result::OK) playing = true;
    }

    void stop() override
    {
        juce::AudioIODeviceCallback* cb = nullptr;
        { const juce::ScopedLock sl (cbLock); cb = callback.exchange (nullptr); }
        if (out != nullptr) out->requestStop();
        if (in != nullptr) in->requestStop();
        playing = false;
        if (cb != nullptr) cb->audioDeviceStopped();
    }

    bool isPlaying() override { return playing; }
    juce::String getLastError() override { return lastError; }
    int getCurrentBufferSizeSamples() override { return framesPerBlock; }
    double getCurrentSampleRate() override { return rate; }
    int getCurrentBitDepth() override { return 32; }
    juce::BigInteger getActiveOutputChannels() const override { juce::BigInteger b; b.setRange (0, numOut, true); return b; }
    juce::BigInteger getActiveInputChannels() const override { juce::BigInteger b; if (in != nullptr) b.setRange (0, numIn, true); return b; }
    int getOutputLatencyInSamples() override { return out != nullptr ? out->getBufferSizeInFrames() : framesPerBlock; }
    int getInputLatencyInSamples() override { return framesPerBlock; }

private:
    bool openStreams()
    {
        oboe::AudioStreamBuilder b;
        b.setDirection (oboe::Direction::Output)
         ->setPerformanceMode (oboe::PerformanceMode::None)
         ->setSharingMode (oboe::SharingMode::Shared)
         ->setFormat (oboe::AudioFormat::Float)
         ->setChannelCount (2)
         ->setFramesPerDataCallback (framesPerBlock)
         ->setBufferCapacityInFrames (framesPerBlock * 4)
         ->setDataCallback (this)
         ->setErrorCallback (this);
        if (wantedRate > 0.0) b.setSampleRate ((int32_t) wantedRate);
        oboe::AudioStream* s = nullptr;
        const auto r = b.openStream (&s);
        if (r != oboe::Result::OK || s == nullptr) { lastError = juce::String ("Oboe : ") + oboe::convertToText (r); return false; }
        out = s;
        out->setBufferSizeInFrames (out->getBufferCapacityInFrames()); // toute la réserve permise
        rate = (double) out->getSampleRate();
        numOut = juce::jlimit (1, 2, out->getChannelCount());

        if (wantedInputs.countNumberOfSetBits() > 0)
        {
            oboe::AudioStreamBuilder bi;
            bi.setDirection (oboe::Direction::Input)
              ->setPerformanceMode (oboe::PerformanceMode::None)
              ->setSharingMode (oboe::SharingMode::Shared)
              ->setFormat (oboe::AudioFormat::Float)
              ->setChannelCount (wantedInputs.countNumberOfSetBits() > 1 ? 2 : 1)
              ->setSampleRate ((int32_t) rate)
              ->setBufferCapacityInFrames (framesPerBlock * 4);
            oboe::AudioStream* si = nullptr;
            if (bi.openStream (&si) == oboe::Result::OK && si != nullptr) { in = si; numIn = juce::jlimit (1, 2, in->getChannelCount()); }
            else numIn = 0; // pas de micro (autorisation refusée…) : la sortie marche quand même
        }
        else numIn = 0;

        interleavedIn.assign ((size_t) maxFrames * 2, 0.0f);
        for (auto& c : outBuf) c.assign ((size_t) maxFrames, 0.0f);
        for (auto& c : inBuf) c.assign ((size_t) maxFrames, 0.0f);
        return true;
    }

    void closeStreams()
    {
        if (out != nullptr) { out->close(); delete out; out = nullptr; }
        if (in != nullptr) { in->close(); delete in; in = nullptr; }
        numIn = 0;
    }

    oboe::DataCallbackResult onAudioReady (oboe::AudioStream*, void* data, int32_t frames) override
    {
        auto* dst = static_cast<float*> (data);
        const juce::ScopedLock sl (cbLock);
        auto* cb = callback.load();
        int done = 0;
        while (done < frames)
        {
            const int n = std::min ((int) frames - done, maxFrames);
            const float* inputs[2] = { inBuf[0].data(), inBuf[1].data() };
            float* outputs[2] = { outBuf[0].data(), outBuf[1].data() };
            if (in != nullptr && numIn > 0)
            {
                std::fill (interleavedIn.begin(), interleavedIn.begin() + (size_t) n * (size_t) numIn, 0.0f);
                const auto got = in->read (interleavedIn.data(), n, 0);
                const int m = got ? std::max (0, (int) got.value()) : 0;
                for (int i = 0; i < n; ++i)
                    for (int c = 0; c < 2; ++c)
                        inBuf[(size_t) c][(size_t) i] = i < m ? interleavedIn[(size_t) (i * numIn + std::min (c, numIn - 1))] : 0.0f;
            }
            if (cb != nullptr)
                cb->audioDeviceIOCallbackWithContext (inputs, numIn, outputs, numOut, n, {});
            else
                for (auto& c : outBuf) std::fill (c.begin(), c.begin() + n, 0.0f);
            for (int i = 0; i < n; ++i)
            {
                dst[(size_t) (done + i) * 2]     = outBuf[0][(size_t) i];
                dst[(size_t) (done + i) * 2 + 1] = outBuf[numOut > 1 ? 1 : 0][(size_t) i];
            }
            done += n;
        }
        return oboe::DataCallbackResult::Continue;
    }

    void onErrorAfterClose (oboe::AudioStream*, oboe::Result) override
    {
        // flux perdu (casque débranché, autre application…) : rouvert depuis le fil des messages
        juce::MessageManager::callAsync ([self = this, alive = aliveFlag]
        {
            if (! *alive) return;
            juce::AudioIODeviceCallback* cb = nullptr;
            { const juce::ScopedLock sl (self->cbLock); cb = self->callback.exchange (nullptr); }
            self->playing = false;
            self->closeStreams();
            if (self->openStreams() && cb != nullptr)
            {
                { const juce::ScopedLock sl (self->cbLock); self->callback.store (cb); }
                if (self->in != nullptr) self->in->requestStart();
                if (self->out != nullptr && self->out->requestStart() == oboe::Result::OK) self->playing = true;
            }
        });
    }

    // garde-fou du rappel différé : l'appareil peut être détruit avant
    std::shared_ptr<bool> aliveFlag = std::make_shared<bool> (true);
    juce::CriticalSection cbLock; // le rappel audio ne tourne jamais pendant qu'on change de destinataire
    oboe::AudioStream* out = nullptr;
    oboe::AudioStream* in = nullptr;
    std::atomic<juce::AudioIODeviceCallback*> callback { nullptr };
    juce::BigInteger wantedInputs, wantedOutputs;
    double wantedRate = 0.0, rate = 48000.0;
    int numOut = 2, numIn = 0;
    bool opened = false, playing = false;
    juce::String lastError;
    std::vector<float> interleavedIn;
    std::array<std::vector<float>, 2> outBuf, inBuf;
};

class StableOboeType final : public juce::AudioIODeviceType
{
public:
    StableOboeType() : juce::AudioIODeviceType (StableOboeDevice::typeName()) {}
    void scanForDevices() override {}
    juce::StringArray getDeviceNames (bool) const override { return { "Sortie stable" }; }
    int getDefaultDeviceIndex (bool) const override { return 0; }
    int getIndexOfDevice (juce::AudioIODevice* d, bool) const override { return d != nullptr ? 0 : -1; }
    bool hasSeparateInputsAndOutputs() const override { return false; }
    juce::AudioIODevice* createDevice (const juce::String&, const juce::String&) override { return new StableOboeDevice ("Sortie stable"); }
};
} // namespace grv
#endif
