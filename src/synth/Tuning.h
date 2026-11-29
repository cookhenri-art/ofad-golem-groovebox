/*
    Groovebox — OFAD — AGPL-3.0-or-later

    Accordages (28 nov. 2026, idée d'Henrico) : le même motif de notes, joué dans un autre accordage, change de
    caractère. Brique commune : d'abord Mycélium, puis les autres synthés et la future batterie en orbites.
      - accordages calculés ou connus (tempéraments historiques, divisions égales autres que 12, gammes de gamelan,
        maqam, série harmonique, octave remplacée par la douzième) ;
      - tonique (la touche qui garde sa hauteur 12 tons égaux) et diapason (la 440 Hz par défaut) ;
      - une touche = un degré : au-delà du dernier degré, la gamme repart une période plus haut (octave, ou
        douzième pour l'accordage à la douzième).
    Rien n'est alloué : tables fixes, calcul direct (fil audio).
*/

#pragma once

#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace grv::synth
{

namespace tuning
{
    struct Table { int count; double period; std::array<double, 32> cents; };

    inline const std::vector<std::string>& names()
    {
        static const std::vector<std::string> n {
            "12 tons \xC3\xA9gaux (standard)", "Juste (gamme de Zarlino)", "Pythagoricien", "M\xC3\xA9sotonique (1/4 de comma)", "Werckmeister III",
            "Quarts de ton (24 \xC3\xA9gaux)", "19 \xC3\xA9gaux", "22 \xC3\xA9gaux", "31 \xC3\xA9gaux", "7 \xC3\xA9gaux", "5 \xC3\xA9gaux", "Slendro (gamelan)", "Pelog (gamelan)",
            "Maqam Rast (3/4 de ton)", "S\xC3\xA9rie harmonique (8 \xC3\xA0 15)", "Douzi\xC3\xA8me en 13 (la 3:1 remplace l'octave)" };
        return n;
    }
    constexpr int count = 16;

    inline const Table& table (int k) noexcept
    {
        static const std::array<Table, count> t = []
        {
            std::array<Table, count> v {};
            auto equal = [] (int n, double period) { Table x { n, period, {} }; for (int i = 0; i < n; ++i) x.cents[(size_t) i] = period * i / n; return x; };
            auto list = [] (std::initializer_list<double> c, double period = 1200.0) { Table x { (int) c.size(), period, {} }; int i = 0; for (auto y : c) x.cents[(size_t) i++] = y; return x; };
            v[0] = equal (12, 1200.0);
            v[1] = list ({ 0, 111.731, 203.910, 315.641, 386.314, 498.045, 590.224, 701.955, 813.686, 884.359, 1017.596, 1088.269 });
            v[2] = list ({ 0, 90.225, 203.910, 294.135, 407.820, 498.045, 611.730, 701.955, 792.180, 905.865, 996.090, 1109.775 });
            v[3] = list ({ 0, 76.049, 193.157, 310.265, 386.314, 503.422, 579.471, 696.578, 772.627, 889.735, 1006.843, 1082.892 });
            v[4] = list ({ 0, 90.225, 192.180, 294.135, 390.225, 498.045, 588.270, 696.090, 792.180, 888.270, 996.090, 1092.180 });
            v[5] = equal (24, 1200.0);
            v[6] = equal (19, 1200.0);
            v[7] = equal (22, 1200.0);
            v[8] = equal (31, 1200.0);
            v[9] = equal (7, 1200.0);
            v[10] = equal (5, 1200.0);
            v[11] = list ({ 0, 231, 474, 717, 955 });                       // valeurs moyennes relevées sur des gamelans
            v[12] = list ({ 0, 120, 270, 540, 670, 785, 950 });
            v[13] = list ({ 0, 200, 350, 500, 700, 900, 1050 });
            v[14] = list ({ 0, 203.910, 386.314, 551.318, 701.955, 840.528, 968.826, 1088.269 });
            v[15] = equal (13, 1901.955);
            return v;
        }();
        return t[(size_t) (k < 0 ? 0 : k >= count ? count - 1 : k)];
    }

    /** Hauteur d'une touche (même échelle que les notes MIDI : 69 = la du diapason) dans l'accordage k. root : tonique
        (0 = do … 11 = si), autour du do 4 ; note fractionnaire (glissé, pitch bend) : fondu entre les deux touches. */
    inline double map (int k, int root, double note) noexcept
    {
        if (k <= 0) return note;
        const auto& t = table (k);
        const auto base = 60 + (root < 0 ? 0 : root > 11 ? 11 : root);
        auto keyCents = [&] (int key)
        {
            const auto steps = key - base;
            const auto per = (int) std::floor ((double) steps / t.count);
            const auto deg = steps - per * t.count;
            return per * t.period + t.cents[(size_t) deg];
        };
        const auto k0 = (int) std::floor (note);
        const auto f = note - (double) k0;
        const auto c0 = keyCents (k0);
        const auto c = f > 1.0e-9 ? c0 + (keyCents (k0 + 1) - c0) * f : c0;
        return (double) base + c / 100.0;
    }
}

} // namespace grv::synth
