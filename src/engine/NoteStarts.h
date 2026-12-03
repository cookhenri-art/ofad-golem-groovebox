#pragma once
// 3 déc. 2026 (Henrico) : notes lancées par l'instrument lui-même (Orbitorium) pendant son rendu.
// Le moteur remet le compte à zéro avant le rendu d'une piste et le lit après : s'il y a eu des
// notes, les sources de modulation de la piste repartent comme pour une note jouée (Note, Un cycle,
// Demi-cycle, Maintien). Fil audio seulement (une variable par fil).
namespace grv::engine
{
    inline thread_local int internalNoteStarts = 0;
    inline thread_local float internalNoteVel = 0.0f;
}
