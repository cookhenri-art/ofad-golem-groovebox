/*
    OFAD GOLEM — AGPL-3.0-or-later

    1er déc. 2026 : « Relais », greffon propre à la MPC / Force (dans GOLEM, le side-chain choisit directement une
    piste). Posé en insert sur la piste qui doit piloter (la grosse caisse), il envoie son son dans un des 4 bus de
    side-chain (mpc/ScBus.h) ; les compresseurs OFAD des autres pistes le lisent avec « Side-chain : Bus 1 à 4 ».
    Sortie normale, ou coupée (piste « fantôme » qui pilote sans s'entendre). Mesure 0 : niveau envoyé.
*/

#pragma once

#include "../ScBus.h"
#include "engine/Module.h"

#include <algorithm>
#include <cmath>

namespace grv::effects
{

using namespace grv::engine;

namespace scsend
{
    enum Slot { bus = 0, level, out, numSlots };
    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "scsend"; m.name = "Relais"; m.role = "Envoi de side-chain"; m.family = "Compresseurs et dynamique"; m.form = "rack";
            m.principle = "Envoie le son de la piste dans un bus de side-chain, lu par les compresseurs des autres pistes";
            m.params = {
                C ("bus", "Bus", { "Bus 1", "Bus 2", "Bus 3", "Bus 4" }, 0),
                P ("level", "Niveau", "dB", -24, 12, 0),
                C ("out", "Sortie", { "Normale", "Coup\xC3\xA9" "e" }, 0),
            };
            m.sections = { { "send", "Envoi de side-chain", "comp", { "bus", "level", "out" }, "main" } };
            m.presets = {
                { "Grosse caisse (bus 1)", { { "bus", 0 } } },
                { "Caisse claire (bus 2)", { { "bus", 1 } } },
                { "Fant\xC3\xB4me (bus 1, coup\xC3\xA9" "e)", { { "bus", 0 }, { "out", 1 } } },
            };
            return m;
        }();
        return d;
    }
}

class SidechainSend final : public Effect
{
public:
    SidechainSend() { (void) grv::mpcport::scbus::shared(); }   // mémoire commune ouverte à la construction
    const ModuleDesc& desc() const noexcept override { return scsend::desc(); }
    void prepare (double, int) override { reset(); }
    void reset() noexcept override { meterLevel = 0.0f; }
    float meter (int i) const noexcept override { return i == 0 ? meterLevel : 0.0f; }
    void process (float* L, float* R, int n, const float* p, double) noexcept override
    {
        using namespace scsend;
        const float g = std::pow (10.0f, std::clamp (p[level], -24.0f, 12.0f) / 20.0f);
        grv::mpcport::scbus::write (std::clamp ((int) p[bus], 0, grv::mpcport::scbus::numBuses - 1), L, R, n, g);
        float pk = 0.0f;
        for (int i = 0; i < n; ++i) pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i])) * g);
        meterLevel = std::max (pk, meterLevel * 0.9f);
        if ((int) p[out] == 1)
        {
            std::fill (L, L + n, 0.0f);
            std::fill (R, R + n, 0.0f);
        }
    }
private:
    float meterLevel = 0.0f;
};

} // namespace grv::effects
