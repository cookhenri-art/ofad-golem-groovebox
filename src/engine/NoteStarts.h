#pragma once
// 3 déc. 2026 (Henrico) : notes lancées par l'instrument lui-même (Orbitorium) pendant son rendu.
// Le moteur remet le compte à zéro avant le rendu d'une piste et le lit après : s'il y a eu des
// notes, les sources de modulation de la piste repartent comme pour une note jouée (Note, Un cycle,
// Demi-cycle, Maintien). Fil audio seulement (une variable par fil).
namespace grv::engine
{
    inline thread_local int internalNoteStarts = 0;
    inline thread_local float internalNoteVel = 0.0f;
    // 12 déc. 2026 (Orbitorium des découpes) : porte d'effet. L'instrument y écrit pendant son rendu l'ouverture
    // voulue de l'entrée des inserts de sa piste (0 fermée, 1 ouverte) ; -1 : pas de porte (inserts normaux).
    inline thread_local float internalFxGate = -1.0f;
}
