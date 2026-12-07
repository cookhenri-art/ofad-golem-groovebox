# Fièvre Rouge (1.7, 7 déc. 2026 ; principe des VA à deux filtres et saturation entre les filtres) : 77 sons de plus.
# o1shape / o2shape : -100 = onde spectrale (o1wave / o2wave, 1..64) … 0 = scie … +100 = impulsion (o1pw : 0 = 50 %, 100 = très étroite)
# routing : 0 SER 4, 1 SER 6, 2 PAR 4, 3 SPLIT · f1mode/f2mode : 0 passe-bas, 1 passe-haut, 2 passe-bande, 3 réjection
# satcurve : 0 arrêt, 1 légère, 2 douce, 3 moyenne, 4 dure, 5 numérique, 6 façonneur · vol > 50 : quantité de saturation
# unison : 0 arrêt, 1 jumeau, 2 quatre voix · fmmode : 0 triangle positif, 1 triangle, 2 onde de l'osc. 1, 3 bruit
from banks_common import Bank, mix, BASS, LEAD, PAD, PLUCK, KEYS, STR, BRASS, ARP, FX, ACID

BASE = dict(o1shape=0, o2shape=0, o2detune=10, oscbal=50, cutoff=1600, reso1=25, env1=40, fa=3, fd=600, fs=30, fr=500,
            aa=2, ad=900, as_=85, ar=450, satcurve=0, vol=50)
BASSE = mix(BASE, voices=1, o2semi=-12, o2detune=6, sub=40, routing=1, cutoff=450, reso1=30, env1=55, fd=260, fs=15, fr=150, ad=600, as_=90, ar=140,
            satcurve=3, vol=68)
LEAD_ = mix(BASE, glide=40, unison=1, unidetune=14, cutoff=2400, reso1=30, env1=35, fd=600, fs=50, as_=100, ar=300, satcurve=3, vol=66, chmix=15, dlsend=20)
NAPPE = mix(BASE, o2detune=18, routing=0, cutoff=1300, reso1=18, env1=18, fa=1100, fd=2500, fs=60, fr=2400, aa=900, ad=2000, as_=90, ar=2500,
            chmix=40, l2cut=12, l2rate=0.15)
PLK = mix(BASE, cutoff=700, reso1=40, env1=75, fa=0.5, fd=200, fs=0, fr=250, aa=0.5, ad=550, as_=0, ar=350, satcurve=4, vol=60, dlsend=25)
CLAV = mix(BASE, cutoff=2000, reso1=12, env1=35, fa=1, fd=900, fs=20, fr=400, aa=1, ad=1400, as_=35, ar=450, velenv=50, velamp=50, chmix=20)
CORD = mix(BASE, o2detune=22, unison=1, unidetune=20, cutoff=3000, reso1=5, env1=10, fa=400, fd=1500, fs=80, fr=1300, aa=380, ad=1500, as_=90, ar=1300, chmix=50)
CUIV = mix(BASE, o2detune=12, cutoff=900, reso1=12, env1=55, fa=60, fd=600, fs=45, fr=300, aa=35, ad=800, as_=85, ar=300, satcurve=2, vol=62)
ACIDE = mix(BASE, voices=1, glide=70, o1shape=0, oscbal=0, routing=1, cutoff=500, reso1=72, env1=70, fd=260, fs=8, ad=400, as_=60, ar=100,
            satcurve=4, vol=74, dlsend=20, dltime=5)


def build():
    b = Bank("fievre")
    add = b.add
    for nm, kw in [
        ("Basse rouge", {}), ("Basse rouge impulsion", dict(o1shape=80, o1pw=30, o2shape=80)), ("Basse SER 6 grasse", dict(reso1=45, satcurve=4, vol=80)),
        ("Basse sinus FM", dict(o1shape=-100, o1wave=1, o2shape=-100, o2wave=1, fmmode=1, fmamt=40, o2semi=0, oscbal=100, sub=0, satcurve=0)),
        ("Basse numérique", dict(satcurve=5, vol=72)), ("Basse façonnée", dict(satcurve=6, vol=70, cutoff=700)), ("Basse spectrale", dict(o1shape=-100, o1wave=50, cutoff=800)),
        ("Basse psy K b b b", dict(fd=140, fs=0, ad=170, as_=0, env1=65, satcurve=4)), ("Basse offbeat rouge", dict(fd=200, fs=0, ad=260, as_=0, cutoff=380)),
        ("Basse synchro rouge", dict(o2sync=1, o2semi=7, oscbal=80, env1=50)), ("Basse unisson jumelle", dict(unison=1, unidetune=10)),
        ("Basse carrée sous-osc.", dict(o1shape=100, o1pw=50, sub=70, cutoff=500, reso1=25, env1=45, fd=260, fs=20)), ("Basse réjection", dict(f1mode=3, reso1=60, cutoff=600)),
        ("Basse ronde sous-osc.", dict(oscbal=0, o1shape=-100, o1wave=2, sub=90, cutoff=300, env1=25, satcurve=2)),
        ("Basse glissée rouge", dict(glide=120)), ("Basse trance offbeat", dict(o2semi=0, o2detune=12, unison=1, fd=180, fs=0, ad=220, as_=0, cutoff=600)),
    ]:
        add(nm, BASS, mix(BASSE, **kw))
    for nm, kw in [
        ("Acide rouge", {}), ("Acide rouge carré", dict(o1shape=100)), ("Acide numérique", dict(satcurve=5, vol=70)),
        ("Acide spectral", dict(o1shape=-70, o1wave=55)), ("Acide qui hurle", dict(reso1=88, env1=85, satcurve=4, vol=85)), ("Acide façonné", dict(satcurve=6, vol=72)),
    ]:
        add(nm, ACID, mix(ACIDE, **kw))
    for nm, kw in [
        ("Lead rouge", {}), ("Lead trance rouge", dict(unison=2, unidetune=22, cutoff=3500, env1=25, dlsend=30)),
        ("Lead psy", dict(o1shape=40, o1pw=30, routing=1, cutoff=1100, reso1=60, env1=60, fd=300, fs=15, satcurve=4, vol=74, dlsend=30, dltime=5)),
        ("Hoover rouge", dict(o1shape=100, o1pw=55, o2detune=40, unison=2, unidetune=35, l1osc=8, l1rate=5.5, glide=120, cutoff=3000, env1=20, chmix=45)),
        ("Lead spectral", dict(o1shape=-100, o1wave=17, o2shape=-100, o2wave=19, cutoff=4000, env1=20, l2shp=30, l2rate=0.3)),
        ("Lead synchro rouge", dict(o2sync=1, o2semi=12, oscbal=90, l3dest=1, l3amt=20, l3rate=0.3, l3shape=1)), ("Lead FM rouge", dict(fmmode=0, fmamt=35, o2semi=12, oscbal=80)),
        ("Lead numérique", dict(satcurve=5, vol=70)), ("Lead doux rouge", dict(satcurve=1, vol=55, cutoff=1500, reso1=10, aa=30)), ("Lead quinte", dict(o2semi=7)),
        ("Lead façonneur", dict(satcurve=6, vol=75, cutoff=3000)), ("Lead orgue spectral", dict(o1shape=-100, o1wave=26, o2shape=-100, o2wave=28, satcurve=2)),
        ("Lead goa", dict(o1shape=-60, o1wave=45, routing=1, reso1=55, env1=55, fd=350, fs=25, satcurve=4, vol=72, dlsend=35)),
        ("Lead réjection", dict(f1mode=3, reso1=55, l2cut=30, l2rate=0.4)),
    ]:
        add(nm, LEAD, mix(LEAD_, **kw))
    for nm, kw in [
        ("Nappe rouge", {}), ("Nappe spectrale", dict(o1shape=-100, o1wave=24, o2shape=-100, o2wave=30)), ("Nappe PAR 4", dict(routing=2, f2mode=1, cut2=20, fbal=50)),
        ("Nappe SPLIT large", dict(routing=3, unipan=100, unison=1, f2mode=0, cut2=-20)), ("Nappe sombre rouge", dict(cutoff=600, reso1=25)),
        ("Nappe chorale", dict(o1shape=-100, o1wave=62, o2shape=-100, o2wave=16, cutoff=2500, chmix=55)), ("Nappe impulsions", dict(o1shape=100, o2shape=100, l1pw=40, l1rate=0.4)),
        ("Nappe lente rouge", dict(aa=2500, ar=4500)), ("Nappe qui monte", dict(at=60, fa=2500, ft=50)), ("Nappe qui s'éteint", dict(at=-50, ft=-40)),
        ("Nappe saturée douce", dict(satcurve=2, vol=65)),
    ]:
        add(nm, PAD, mix(NAPPE, **kw))
    for nm, kw in [
        ("Pluck rouge", {}), ("Pluck spectral", dict(o1shape=-100, o1wave=36, satcurve=0)), ("Pluck numérique", dict(satcurve=5)),
        ("Pluck SER 6", dict(routing=1, reso1=55)), ("Pluck façonné", dict(satcurve=6, vol=70)), ("Pluck trance", dict(unison=1, unidetune=18, cutoff=900, dlsend=35)),
        ("Pluck psy", dict(o1shape=50, o1pw=40, env1=85, fd=140)), ("Pluck cloche", dict(o1shape=-100, o1wave=33, o2shape=-100, o2wave=38, satcurve=0, ad=1200)),
    ]:
        add(nm, PLUCK, mix(PLK, **kw))
    for nm, kw in [
        ("Clavier rouge", {}), ("Orgue rouge", dict(o1shape=-100, o1wave=23, o2shape=-100, o2wave=25, env1=0, cutoff=6000, as_=100, ad=100, ar=120)),
        ("Accords rouges", dict(cutoff=1000, env1=45, ad=600, as_=20)), ("Accords SPLIT rouges", dict(routing=3, f2mode=1, cut2=30, unipan=90, unison=1)),
        ("Stab trance rouge", dict(unison=2, unidetune=25, cutoff=900, reso1=30, env1=75, fd=220, fs=0, ad=400, as_=0, satcurve=3, vol=66, dlsend=35)),
        ("Clavier FM rouge", dict(fmmode=1, fmamt=30, o2semi=12, o1shape=-100, o1wave=1)), ("Clavinette rouge", dict(o1shape=90, o1pw=60, f1mode=2, cutoff=1400, reso1=30)),
    ]:
        add(nm, KEYS, mix(CLAV, **kw))
    for nm, kw in [("Cordes rouges", {}), ("Cordes lentes rouges", dict(aa=900, ar=2200)), ("Cordes spectrales", dict(o1shape=-80, o1wave=48)), ("Cordes pincées rouges", dict(aa=1, as_=0, ad=500, ar=400, env1=40))]:
        add(nm, STR, mix(CORD, **kw))
    for nm, kw in [("Cuivres rouges", {}), ("Cuivres brillants rouges", dict(cutoff=1400, env1=60)), ("Cuivres spectraux", dict(o1shape=-100, o1wave=61)), ("Stab cuivré rouge", dict(ad=300, as_=0, fd=250, fs=0))]:
        add(nm, BRASS, mix(CUIV, **kw))
    for nm, kw in [("Arpège rouge", dict(arp_mode=1, arp_oct=2)), ("Arpège spectral", dict(o1shape=-100, o1wave=40, arp_mode=3, arp_oct=2)),
                   ("Arpège trance rouge", dict(unison=1, arp_mode=1, arp_oct=3, dlsend=35)), ("Arpège aléatoire rouge", dict(arp_mode=6, arp_oct=2))]:
        add(nm, ARP, mix(PLK, **kw))
    for nm, kw in [
        ("Sirène rouge", dict(l3dest=0, l3amt=60, l3rate=0.5, l3shape=1)), ("Vent rouge", dict(oscbal=100, o2shape=0, noise=100, cutoff=900, reso1=60, f1mode=2, l2cut=30, l2rate=0.2)),
        ("Rayon synchro", dict(o2sync=1, o2semi=24, oscbal=100, l3dest=1, l3amt=80, l3rate=0.25, l3shape=2)), ("Façonneur fou", dict(satcurve=6, vol=95, l2cut=40, l2rate=3)),
        ("Bruit numérique", dict(noise=80, oscbal=100, satcurve=5, vol=90, f1mode=2)),
    ]:
        add(nm, FX, mix(NAPPE, **kw))
    return b
