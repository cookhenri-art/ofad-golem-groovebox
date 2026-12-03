// Groovebox — OFAD — AGPL-3.0-or-later
// 30 nov. 2026 : réglages de l'Orbitorium (même règle que isOrbiParamId dans src/engine/Params.h). Synthés : « omon »,
// « om1note »… ; batteries : « orbion », « ob1pad »… Un son enregistré pendant que l'Orbitorium est en marche emporte
// ces réglages ; un son qui n'en a pas laisse les orbites de la piste à leur place.

const MEL_GLOBALS = new Set(["omon", "omswing", "omscale", "omroot", "omoct", "omscaleonly", "omrange", "omprog", "omchord",
  "omevol", "omevolper", "omseed", "omkeymove", "omkeyper", "omkp1", "omkp2", "omkp3", "omkp4", "omkp5",
  // 30 nov. 2026 : « Composition » (comme le moteur)
  "omvoice", "om7th", "ombass", "omform", "omborrow", "omaccf", "omacct",
  // 2 déc. 2026 : le cercle (v8)
  "omcircle", "omret", "omlife", "omretf", "omretl"]);

export function isOrbiParamId(id: string): boolean {
  return id.startsWith("orbi") || /^o[mb]\d/.test(id) || MEL_GLOBALS.has(id);
}
