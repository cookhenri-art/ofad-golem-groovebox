// Groovebox — OFAD — AGPL-3.0-or-later
// 1.7 (7 déc. 2026) : captures de Fièvre Rouge et de Titane Noir, prises
// dans l'aperçu de l'interface (moteur simulé). PC : 1600 × 1000 en ×2.
// Prérequis : « npm run build » puis « npx vite preview --port 4323 » dans ui/ ; Playwright installé.
// Usage : MYC_VALUES=<fichier.json> node scripts/make-shots-1.7.cjs <dossier de sortie> [nom…]
//         (GOLEM_LANG=en : interface anglaise ; CHROME=<chemin> : navigateur à utiliser)
const { chromium } = require("playwright");
const fs = require("fs");
const path = require("path");
const ROOT = path.join(__dirname, "..");
const out = process.argv[2] || "captures-1.7";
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
async function preset(p, bank, name, drum = false, type = process.env.SHOT_TYPE || "myc") {
  if (VALUES[name]) await p.evaluate((sh) => { window.__shot = sh; }, { type, values: VALUES[name], name });
  await p.getByRole("button", { name: new RegExp(`^${rx(T(drum ? "Kit · préréglages" : "Préréglages"))}$`) }).first().click(); await wait(p, 600);
  await p.locator("button:visible").filter({ hasText: new RegExp(`^\\W*${rx(T(bank))}$`) }).last().click({ timeout: 8000 }); await wait(p, 400);
  await p.locator("button:visible").filter({ hasText: new RegExp(`${rx(T(name))}$`) }).first().click({ timeout: 8000 }); await wait(p, 600);
  await p.getByRole("button", { name: new RegExp(`^${rx(T("Fermer"))}$`) }).first().click({ timeout: 8000 }); await wait(p, 600);
}
/** Son d'usine par la flèche « suivant » de l'en-tête (n fois depuis « Aucun préréglage »). */
async function nextPreset(p, n, name, type) {
  if (VALUES[name]) await p.evaluate((sh) => { window.__shot = sh; }, { type, values: VALUES[name], name });
  for (let i = 0; i < n; ++i) { await p.locator(".face-preset button").last().click(); await wait(p, 500); }
}
/** Comme scripts/make-thumbs.cjs : première page, taille ajustée, rangée de pas masquée. */
async function thumbPrep(p) {
  const big = p.getByRole("button", { name: /^Taille : grande$/ }).first(); if (await big.count()) { await big.click(); await wait(p, 600); }
  const hide = p.getByRole("button", { name: /^Masquer ▾$/ }).first(); if (await hide.count()) { await hide.click(); await wait(p, 600); }
}
async function page(p, label) { await p.locator(".face [role=tab], .face button").filter({ hasText: new RegExp(`^${rx(T(label))}$`) }).first().click(); await wait(p, 900); }
/** Préréglage par style de l'Orbitorium (le menu « Préréglage » de la page). */
async function orbiPreset(p, name) { await p.locator(".orbi-presets select").first().selectOption(name); await wait(p, 800); }
/** Lecture (l'aperçu fait tourner les orbites). */
async function play(p) { const b = p.getByRole("button", { name: new RegExp(`^(${rx(T("Lecture"))}|Play)`, "i") }); if (await b.count()) { await b.first().click(); await wait(p, 1200); } }

const SHOTS = {
  "pc-fievre": { run: async (p) => { await open(p, "Polys", "Fièvre Rouge"); await preset(p, "Leads", "Lead fiévreux", false, "fievre"); } },
  "pc-fievre-mod": { run: async (p) => { await open(p, "Polys", "Fièvre Rouge"); await nextPreset(p, 2, "Lead fiévreux", "fievre"); await page(p, "Modulations et effets"); } },
  "pc-titane": { run: async (p) => { await open(p, "Nappes", "Titane Noir"); await nextPreset(p, 2, "Hyper-nappe titane", "titane"); } },
  "pc-titane-mod": { run: async (p) => { await open(p, "Nappes", "Titane Noir"); await nextPreset(p, 4, "Chœur de formants", "titane"); await page(p, "Modulations et effets"); } },
  "tel-fievre": { vp: { width: 915, height: 412 }, scale: 2.5, run: async (p) => { await open(p, "Polys", "Fièvre Rouge"); } },
  "tel-titane": { vp: { width: 915, height: 412 }, scale: 2.5, run: async (p) => { await open(p, "Nappes", "Titane Noir"); } },
  // miniatures du choix des instruments (1920 × 1080, recadrées par scripts/make-thumbs.py)
  "thumb-fievre": { vp: { width: 1920, height: 1080 }, scale: 1, run: async (p) => { await open(p, "Polys", "Fièvre Rouge"); await thumbPrep(p); } },
  "thumb-titane": { vp: { width: 1920, height: 1080 }, scale: 1, run: async (p) => { await open(p, "Nappes", "Titane Noir"); await thumbPrep(p); } },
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
