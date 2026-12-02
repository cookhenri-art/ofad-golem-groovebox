// Groovebox — OFAD — AGPL-3.0-or-later
// 1.4 (29 nov. 2026) : captures de Mycélium et de l'Orbitorium pour la notice, la page GitHub et les posts, prises
// dans l'aperçu de l'interface (moteur simulé). PC : 1600 × 1000 en ×2.
// Prérequis : « npm run build » puis « npx vite preview --port 4323 » dans ui/ ; Playwright installé.
// Usage : MYC_VALUES=<fichier.json> node scripts/make-shots-1.4.cjs <dossier de sortie> [nom…]
//         (GOLEM_LANG=en : interface anglaise ; CHROME=<chemin> : navigateur à utiliser)
const { chromium } = require("playwright");
const fs = require("fs");
const path = require("path");
const ROOT = path.join(__dirname, "..");
const out = process.argv[2] || "captures-1.4";
const only = process.argv.slice(3);
fs.mkdirSync(out, { recursive: true });
const URL = "http://localhost:4323/";
const LANG = process.env.GOLEM_LANG === "en" ? "en" : "fr";
const EN = LANG === "en" ? JSON.parse(fs.readFileSync(path.join(ROOT, "ui", "src", "i18n", "en.json"), "utf8")) : {};
const T = (fr) => (LANG === "en" ? EN[fr] ?? fr : fr);
const rx = (s) => s.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
const PC = { width: 1600, height: 1000 };
const wait = (p, ms = 300) => p.waitForTimeout(ms);
// Les sons d'usine de Mycélium passent par des fonctions : leurs réglages sont lus dans un fichier JSON
// { nom : [valeurs 0..1 dans l'ordre des réglages] } écrit par le moteur (comme pour Croc Glacé en 1.3)
const VALUES = process.env.MYC_VALUES && fs.existsSync(process.env.MYC_VALUES) ? JSON.parse(fs.readFileSync(process.env.MYC_VALUES, "utf8")) : {};

async function nav(p, name) { await p.getByRole("button", { name: new RegExp(`^${rx(T(name))}$`, "i") }).first().click(); await wait(p, 350); }
/** Pose l'instrument sur la piste 6 et ouvre sa façade (taille d'origine : en grande taille, la page Orbitorium déborde). */
async function open(p, family, name) {
  await nav(p, "Pistes"); await p.click(".track-row >> nth=5"); await wait(p, 200);
  await p.getByRole("tab", { name: T(family) }).first().click(); await wait(p, 200);
  const it = p.locator(".browser").getByText(T(name), { exact: true }).first();
  await it.scrollIntoViewIfNeeded(); await it.click(); await wait(p, 400);
  const put = p.getByRole("button", { name: new RegExp(`^${rx(T("Mettre"))}`) });
  if (await put.count()) await put.first().click(); else await it.dblclick();
  await wait(p, 700);
  await nav(p, "Pistes");
  const n = p.locator(`input[aria-label="Nom de la piste"], input[aria-label="${T("Nom de la piste")}"]`).first();
  if (await n.count()) { await n.fill(T(name)); await n.press("Tab"); await wait(p, 300); }
  await p.getByRole("button", { name: /ouvrir (le )?synth|ouvrir la batterie|open (the )?synth|open the drum/i }).first().click(); await wait(p, 1000);
  const m = p.getByRole("button", { name: /^(Masquer|Hide)/ }); if (await m.count()) { await m.first().click(); await wait(p); }
}
/** Son d'usine par la liste des préréglages (banque, puis son). */
async function preset(p, bank, name, drum = false) {
  if (VALUES[name]) await p.evaluate((sh) => { window.__shot = sh; }, { type: "myc", values: VALUES[name], name });
  await p.getByRole("button", { name: new RegExp(`^${rx(T(drum ? "Kit · préréglages" : "Préréglages"))}$`) }).first().click(); await wait(p, 600);
  await p.locator("button:visible").filter({ hasText: new RegExp(`^\\W*${rx(T(bank))}$`) }).last().click({ timeout: 8000 }); await wait(p, 400);
  await p.locator("button:visible").filter({ hasText: new RegExp(`${rx(T(name))}$`) }).first().click({ timeout: 8000 }); await wait(p, 600);
  await p.getByRole("button", { name: new RegExp(`^${rx(T("Fermer"))}$`) }).first().click({ timeout: 8000 }); await wait(p, 600);
}
async function page(p, label) { await p.locator(".face [role=tab], .face button").filter({ hasText: new RegExp(`^${rx(T(label))}$`) }).first().click(); await wait(p, 900); }
/** Préréglage par style de l'Orbitorium (le menu « Préréglage » de la page). */
async function orbiPreset(p, name) { await p.locator(".orbi-presets select").first().selectOption(name); await wait(p, 800); }
/** Lecture (l'aperçu fait tourner les orbites). */
async function play(p) { const b = p.getByRole("button", { name: new RegExp(`^(${rx(T("Lecture"))}|Play)`, "i") }); if (await b.count()) { await b.first().click(); await wait(p, 1200); } }

const SHOTS = {
  "pc-myc": { run: async (p) => { await open(p, "Nappes", "Mycélium"); await preset(p, "Gamelan", "Gamelan balinais"); await page(p, "Accueil"); } },
  "pc-myc-reseau": { run: async (p) => { await open(p, "Nappes", "Mycélium"); await preset(p, "Gamelan", "Gamelan balinais"); await page(p, "Réseau"); } },
  "pc-myc-gamelan": { run: async (p) => { await open(p, "Nappes", "Mycélium"); await preset(p, "Gamelan", "Gamelan balinais"); await page(p, "Orbitorium"); await orbiPreset(p, "Pluck 3-3-2"); } },
  "pc-orbi": { run: async (p) => { await open(p, "Polys", "Good Doctor 2"); await page(p, "Orbitorium"); await orbiPreset(p, "Question / réponse à deux orbites"); } },
  "pc-orbi-batterie": { run: async (p) => { await open(p, "Batteries", "Club 90"); await page(p, "Orbitorium"); await orbiPreset(p, "Tribe roulante (toms qui se répondent)"); } },
  // 1.4 (1er déc. 2026) : la « Composition » (voix des accords, accord en cours sur le petit clavier), orbite 1 qui joue les accords
  "pc-orbi-compo": { run: async (p) => { await open(p, "Polys", "Good Doctor 2"); await page(p, "Orbitorium"); await orbiPreset(p, "Accords piano");
      await p.locator(".orbi-chip").nth(1).evaluate((e) => e.click()); await wait(p, 400); },
    post: async (p) => { await p.locator(".orbi-compo").first().evaluate((e) => e.scrollIntoView({ block: "start" })); await wait(p, 400); } },
  // 1er déc. 2026 (soir) : l'orbite choisie (rythme, notes, fin de phrase, ornements) et « Mon motif »
  "pc-orbi-fin": { run: async (p) => { await open(p, "Polys", "Good Doctor 2"); await page(p, "Orbitorium"); await orbiPreset(p, "Question / réponse à deux orbites");
      await p.locator(".orbi-chip").nth(2).evaluate((e) => e.click()); await wait(p, 400); },
    post: async (p) => { await p.locator(".orbi-orbit .orbi-ens-tag").filter({ hasText: new RegExp(`^${rx(T("Fin de phrase"))}$`, "i") }).first().evaluate((e) => e.scrollIntoView({ block: "start" })); await wait(p, 400); } },
  "pc-orbi-monmotif": { run: async (p) => { await open(p, "Polys", "Good Doctor 2"); await page(p, "Orbitorium"); await orbiPreset(p, "Mon motif (à réécrire)");
      await p.locator(".orbi-chip").nth(1).evaluate((e) => e.click()); await wait(p, 400); },
    post: async (p) => { await p.locator(".orbi-mymotif").first().evaluate((e) => e.scrollIntoView({ block: "center" })); await wait(p, 400); } },
  // 2 déc. 2026 (release 1.4) : le séquenceur en avant : « Tout le kit » (variation d'ensemble) et la fin de phrase d'une orbite de batterie
  "pc-orbi-kit": { run: async (p) => { await open(p, "Batteries", "Club 90"); await page(p, "Orbitorium"); await orbiPreset(p, "Tribe roulante (toms qui se répondent)"); },
    post: async (p) => { await p.locator(".orbi-ens-tag").filter({ hasText: new RegExp(`^${rx(T("Tout le kit"))}$`, "i") }).first().evaluate((e) => e.scrollIntoView({ block: "start" })); await wait(p, 400); } },
  "pc-orbi-fin-batterie": { run: async (p) => { await open(p, "Batteries", "Club 90"); await page(p, "Orbitorium"); await orbiPreset(p, "Trance 4/4");
      await p.locator(".orbi-chip").nth(1).evaluate((e) => e.click()); await wait(p, 400); },
    post: async (p) => { await p.locator(".orbi-orbit .orbi-ens-tag").filter({ hasText: new RegExp(`^${rx(T("Fin de phrase"))}$`, "i") }).first().evaluate((e) => e.scrollIntoView({ block: "center" })); await wait(p, 400); } },
  // 2 déc. 2026 : la ligne « Le hasard touche » (orbites 1 et 2, rythme et motif seulement)
  "pc-orbi-aim": { run: async (p) => { await open(p, "Polys", "Good Doctor 2"); await page(p, "Orbitorium"); await orbiPreset(p, "Question / réponse à deux orbites");
      const b = p.locator(".orbi-aim button");
      for (const i of [1, 4, 5, 6, 7, 8, 9]) await b.nth(i).evaluate((e) => e.click());
      for (const t of [T("Notes"), T("Fin de phrase"), T("Accents"), T("Gamme / accords")]) await p.locator(".orbi-aim button").filter({ hasText: new RegExp(`^${rx(t)}$`) }).first().evaluate((e) => e.click());
      await wait(p, 300); },
    post: async (p) => { await p.locator(".orbi-aim").first().evaluate((e) => e.scrollIntoView({ block: "center" })); await wait(p, 300); } },
  // vérification : tout le panneau de droite, en tranches (le panneau défile dans la façade)
  "verif-panneau": { run: async (p) => { await open(p, "Polys", "Good Doctor 2"); await page(p, "Orbitorium");
      await orbiPreset(p, process.env.ORBI_PRESET || "Question / réponse à deux orbites"); await p.locator(".orbi-chip").nth(+(process.env.ORBI_CHIP || 2)).evaluate((e) => e.click()); await wait(p, 400); },
    post: async (p) => {
      const side = p.locator(".orbi-side").first();
      const box = await side.evaluate((e) => { let s = e.parentElement; while (s && !(s.scrollHeight > s.clientHeight + 20 && /auto|scroll/.test(getComputedStyle(s).overflowY))) s = s.parentElement;
        if (s) s.setAttribute("data-shot-scroll", "1"); const r = (s ?? e).getBoundingClientRect(), q = e.getBoundingClientRect(); return { h: s ? s.scrollHeight : 0, ch: s ? s.clientHeight : 0, x: q.x, y: r.y, w: q.width, hh: r.height }; });
      console.log("panneau", JSON.stringify(box));
      for (let k = 0, top = 0; k < 12 && top < box.h; ++k, top += box.ch - 60) {
        await p.evaluate((t) => { const s = document.querySelector("[data-shot-scroll]"); if (s) s.scrollTop = t; }, top); await wait(p, 300);
        await p.screenshot({ path: path.join(out, `verif-panneau-${k + 1}.png`), clip: { x: box.x, y: box.y, width: box.w, height: box.hh } });
      }
    } },
};

(async () => {
  const b = await chromium.launch(process.env.CHROME ? { executablePath: process.env.CHROME } : {});
  for (const [name, s] of Object.entries(SHOTS)) {
    if (only.length && !only.includes(name)) continue;
    const p = await b.newPage({ viewport: s.vp ?? PC, deviceScaleFactor: s.scale ?? 2 });
    const errs = []; p.on("pageerror", (e) => errs.push(e.message));
    try {
      if (LANG === "en") await p.addInitScript(() => { try { localStorage.setItem("groovebox.lang", "en"); } catch {} });
      await p.goto(URL); await wait(p, 1600);
      await s.run(p); await wait(p, 2600); // les messages (« Préréglage … ») s'effacent
      await p.evaluate(() => document.querySelectorAll(".face-body, .face, .fp-page").forEach((e) => { e.scrollTop = 0; }));
      await wait(p, 300);
      if (s.post) await s.post(p);
      if (s.el) await p.locator(s.el).first().screenshot({ path: path.join(out, name + ".png") });
      else await p.screenshot({ path: path.join(out, name + ".png") });
      console.log("ok", name, errs.length ? "ERREURS " + errs.slice(0, 2).join(" | ") : "");
    } catch (e) { console.log("ÉCHEC", name, String(e).split("\n")[0]); if (process.env.SHOT_DEBUG) await p.screenshot({ path: path.join(out, name + "-echec.png") }); }
    await p.close();
  }
  await b.close();
})();
