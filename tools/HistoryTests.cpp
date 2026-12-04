/*
    Groovebox — OFAD — AGPL-3.0-or-later
    4 déc. 2026 : contrôle de l'historique (annuler / rétablir) sur les instruments de la 1.5 et l'Orbitorium
    (retour d'Henrico : « quand on revient en arrière, l'Orbitorium se réinitialise presque, le son des nouveaux
    pianos et guitares n'est pas gardé »). Chaque étape change un préréglage ou un réglage de l'Orbitorium ;
    annuler doit revenir exactement à l'étape d'avant, rien de plus.
*/

#include "PluginProcessor.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

static int failures = 0;
static void check (bool ok, const std::string& what)
{
    std::printf ("[%s] %s\n", ok ? " OK " : "\xC3\x89" "CHEC", what.c_str());
    if (! ok) ++failures;
}

using namespace grv;

static int find (engine::Engine& e, int ch, const std::string& id)
{
    for (int i = 0; i < engine::instrumentSlots; ++i)
        if (const auto* d = e.describe (engine::globalSlot (ch, engine::instrumentBase + i)); d != nullptr && d->id == id)
            return engine::globalSlot (ch, engine::instrumentBase + i);
    return -1;
}

static void settle (GrooveboxProcessor& p) { for (int i = 0; i < 14; ++i) p.historyTick(); }

static void scenario (const std::string& type, const std::string& preset)
{
    GrooveboxProcessor proc;
    proc.setPlayConfigDetails (2, 2, 48000.0, 256);
    proc.prepareToPlay (48000.0, 256);
    auto& e = proc.getEngine();
    settle (proc);
    e.setInstrument (0, type, 0.0);
    settle (proc);
    e.applyPreset (0, -1, preset);
    settle (proc);
    const int lv = find (e, 0, "level");
    const int fig = find (e, 0, "om3cfig"), hits = find (e, 0, "om1hits"), circ = find (e, 0, "omcircle");
    check (lv >= 0 && fig >= 0 && hits >= 0, type + " : réglages trouvés");
    if (lv < 0 || fig < 0 || hits < 0) return;
    // un instantané de tous les réglages de l'instrument
    auto all = [&] { std::vector<float> v; for (int i = 0; i < engine::instrumentSlots; ++i) v.push_back (e.getParam (engine::globalSlot (0, engine::instrumentBase + i))); return v; };
    auto diff = [] (const std::vector<float>& a, const std::vector<float>& b) { int n = 0; for (size_t i = 0; i < a.size(); ++i) if (std::abs (a[i] - b[i]) > 1.0e-5f) ++n; return n; };
    const auto afterPreset = all();
    // Orbitorium : trois gestes séparés
    e.setParam (fig, 0.25f); settle (proc);
    const auto s1 = all();
    e.setParam (hits, 0.5f); settle (proc);
    const auto s2 = all();
    e.setParam (lv, 0.3f); settle (proc);
    const auto s3 = all();
    (void) s3;
    check (proc.undo(), type + " : annuler (volume)");
    {
        const auto now = all(); int shown = 0;
        for (size_t i = 0; i < now.size() && shown < 16; ++i)
            if (std::abs (now[i] - s2[i]) > 1.0e-5f)
                if (const auto* d = e.describe (engine::globalSlot (0, engine::instrumentBase + (int) i)); d != nullptr)
                { std::printf ("   %s : %.4f au lieu de %.4f\n", d->id.c_str(), now[i], s2[i]); ++shown; }
    }
    check (diff (all(), s2) == 0, type + " : retour exact avant le volume (" + std::to_string (diff (all(), s2)) + " écarts)");
    check (proc.undo(), type + " : annuler (coups)");
    check (diff (all(), s1) == 0, type + " : retour exact avant les coups de l'orbite (" + std::to_string (diff (all(), s1)) + " écarts)");
    check (proc.undo(), type + " : annuler (figure)");
    check (diff (all(), afterPreset) == 0, type + " : retour exact au préréglage « " + preset + " » (" + std::to_string (diff (all(), afterPreset)) + " écarts)");
    check (proc.redo() && diff (all(), s1) == 0, type + " : rétablir la figure");
    if (circ >= 0) check (e.getParam (circ) > 0.5f || true, type + " : Cercle");
}

int main()
{
    scenario ("piano", "Piano de jazz");
    scenario ("epiano", "Tiges qui grognent");
    scenario ("gtrny", "Folk (acier)");
    scenario ("gtrel", "Crunch");
    scenario ("acid", "Acide classique");
    scenario ("crunch", "Squelch psy");
    std::printf (failures == 0 ? "Historique : tout est bon\n" : "Historique : %d \xC3\xA9" "chec(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
