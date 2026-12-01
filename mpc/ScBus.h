/*
    OFAD GOLEM — AGPL-3.0-or-later

    1er déc. 2026 : bus de side-chain des greffons MPC / Force.

    Sur la machine, un effet ne reçoit que le son de la piste où il est inséré : il n'y a pas d'entrée de
    side-chain. Comme le couple « Mother Ducker » / « Mother Ducker Input » d'Akai, le greffon « Relais » posé sur
    la piste qui doit piloter (la grosse caisse) écrit son signal dans un des 4 bus ; les compresseurs (réglage
    « Side-chain » : Bus 1 à 4) le lisent pour leur détection.

    Les greffons tournent dans le même processus que la machine mais chacun dans sa propre bibliothèque : la
    mémoire commune est un petit fichier projeté en mémoire (/dev/shm, sinon /tmp), ouvert à la construction,
    jamais dans le fil audio. Chaque bus est un anneau de 4096 trames stéréo et un compteur de trames écrites :
    le lecteur prend les dernières trames écrites (au plus un bloc de retard selon l'ordre des pistes, sans
    importance pour une détection) et se tait si le compteur ne bouge plus (piste coupée, Relais retiré).
*/

#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace grv::mpcport::scbus
{

constexpr int numBuses = 4;
constexpr std::uint32_t ringSize = 4096;              // puissance de 2
constexpr std::uint32_t ringMask = ringSize - 1;
constexpr std::uint32_t magic = 0x4F534342u;          // « OSCB »
constexpr std::uint32_t layoutVersion = 1;

struct Bus
{
    std::atomic<std::uint32_t> written;               // trames écrites depuis le début (repli sur 32 bits)
    std::uint32_t pad[15];
    float l[ringSize];
    float r[ringSize];
};

struct Shared
{
    std::atomic<std::uint32_t> magicWord;
    std::uint32_t version;
    std::uint32_t pad[14];
    Bus bus[numBuses];
};

static_assert (std::atomic<std::uint32_t>::is_always_lock_free, "compteur sans verrou");

/** Mémoire commune à tous les greffons OFAD du processus (nullptr si le système refuse). */
inline Shared* shared() noexcept
{
    static Shared* s = []() -> Shared*
    {
        const char* paths[] = { "/dev/shm/ofad-golem-sidechain-1", "/tmp/ofad-golem-sidechain-1" };
        for (const char* p : paths)
        {
            const int fd = ::open (p, O_RDWR | O_CREAT, 0666);
            if (fd < 0) continue;
            struct stat st {};
            if (::fstat (fd, &st) != 0 || (st.st_size < (off_t) sizeof (Shared) && ::ftruncate (fd, (off_t) sizeof (Shared)) != 0))
            { ::close (fd); continue; }
            void* m = ::mmap (nullptr, sizeof (Shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
            ::close (fd);
            if (m == MAP_FAILED) continue;
            auto* sh = static_cast<Shared*> (m);
            // fichier neuf (rempli de zéros) ou d'une autre disposition : remis à zéro une fois
            if (sh->magicWord.load (std::memory_order_acquire) != magic || sh->version != layoutVersion)
            {
                std::memset (static_cast<void*> (sh->bus), 0, sizeof (sh->bus));
                sh->version = layoutVersion;
                sh->magicWord.store (magic, std::memory_order_release);
            }
            return sh;
        }
        return nullptr;
    }();
    return s;
}

/** Écriture d'un morceau dans le bus b (0..3), dans le fil audio : pas d'allocation, pas de verrou. */
inline void write (int b, const float* L, const float* R, int n, float gain) noexcept
{
    auto* sh = shared();
    if (sh == nullptr || b < 0 || b >= numBuses || n <= 0) return;
    auto& bus = sh->bus[b];
    const std::uint32_t w = bus.written.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        const auto k = (w + (std::uint32_t) i) & ringMask;
        bus.l[k] = L[i] * gain;
        bus.r[k] = (R ? R[i] : L[i]) * gain;
    }
    bus.written.store (w + (std::uint32_t) n, std::memory_order_release);
}

/** Lecteur d'un bus (un par compresseur) : les n dernières trames écrites, ou du silence. */
struct Reader
{
    std::uint32_t lastW = 0;
    int stale = 1 << 20;

    void read (int b, float* L, float* R, int n, double sampleRate) noexcept
    {
        auto* sh = shared();
        if (sh == nullptr || b < 0 || b >= numBuses || n <= 0)
        {
            std::fill (L, L + std::max (0, n), 0.0f); std::fill (R, R + std::max (0, n), 0.0f); return;
        }
        auto& bus = sh->bus[b];
        const std::uint32_t w = bus.written.load (std::memory_order_acquire);
        if (w == lastW) stale += n; else { stale = 0; lastW = w; }
        // plus rien d'écrit depuis 80 ms : la piste qui pilote ne joue plus (ou le Relais a été retiré)
        if (stale > (int) (0.08 * sampleRate) || n > (int) ringSize / 2)
        {
            std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f); return;
        }
        const std::uint32_t start = w - (std::uint32_t) n;
        for (int i = 0; i < n; ++i)
        {
            const auto k = (start + (std::uint32_t) i) & ringMask;
            L[i] = bus.l[k];
            R[i] = bus.r[k];
        }
    }
};

} // namespace grv::mpcport::scbus
