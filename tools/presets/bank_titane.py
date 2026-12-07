# Titane Noir (1.7, 7 déc. 2026 ; principe de la génération TI des VA à saturation entre filtres) : 80 sons de plus.
# o1mode : 0 classique, 1 hyper-scie (o1saws 1..9, o1spread, o1sidemix), 2 table (o1wave = onde de départ, o1index = position
#   sur 15 ondes), 3 formants (o1formant 0..100 = 1 à 8 fois la fréquence) · o2mode : 0 classique, 1 table (o2index)
# o?shape : -100 = onde spectrale (o?wave 1..64) … 0 = scie … +100 = impulsion · o1lvl / o2lvl / o3lvl / ring / sub / noise : mélangeur
# routing : 0 SER 4, 1 SER 6, 2 PAR 4, 3 SPLIT · f1mode : 0 passe-bas, 1 passe-haut, 2 passe-bande, 3 réjection, 4 échelle 24 dB,
#   5 échelle 12 dB · satcurve : 0 arrêt … 6 façonneur, 7 redresseur, 8 bits, 9 échantillonnage (vol > 50 : quantité)
# envidx : env. du filtre vers la position des tables et le formant · l1idx : LFO 1 (par voix) vers tables et formant
# l3dest : 0 hauteurs, 1 tables, 2 formant, 3 écart des scies, 4 volume, 5 coupure 2
from banks_common import Bank, mix, BASS, LEAD, PAD, PLUCK, KEYS, STR, BRASS, ARP, FX, ACID

BASE = dict(o1mode=0, o1shape=0, o1lvl=80, cutoff=2400, reso1=20, env1=25, fa=5, fd=900, fs=40, fr=900,
            aa=20, ad=1200, as_=85, ar=1200, satcurve=0, vol=50)
HYPER = mix(BASE, o1mode=1, o1saws=7, o1spread=35, o1sidemix=70)
NAPPE = mix(BASE, cutoff=3000, env1=10, fa=1200, fd=2500, fs=70, fr=2600, aa=1100, ad=2500, as_=90, ar=2800, chmix=35, rvmix=35, rvsize=75, rvdecay=4.5)
NAPPE_H = mix(NAPPE, o1mode=1, o1saws=9, o1spread=40, o1sidemix=75)
NAPPE_T = mix(NAPPE, o1mode=2, o1wave=11, o1index=20, l1idx=30, l1rate=0.12, l1shape=0)
NAPPE_F = mix(NAPPE, o1mode=3, o1wave=62, o1formant=25, l3dest=2, l3amt=35, l3rate=0.08)
BASSE = mix(BASE, voices=1, sub=45, f1mode=4, cutoff=380, reso1=35, env1=50, fa=1, fd=280, fs=12, fr=150,
            aa=1, ad=600, as_=80, ar=150, satcurve=2, vol=66)
LEAD_ = mix(HYPER, voices=1, glide=50, o1saws=5, o1spread=22, cutoff=3500, reso1=25, env1=30, fd=600, fs=50, aa=3, as_=100, ar=300,
            satcurve=3, vol=64, dlsend=22, rvmix=12)
PLK = mix(BASE, o1mode=2, o1wave=33, envidx=55, cutoff=2400, env1=45, fa=0.5, fd=250, fs=0, fr=300, aa=0.5, ad=650, as_=0, ar=400,
          dlsend=28, rvmix=18)
CLAV = mix(BASE, o1mode=2, o1wave=23, cutoff=4000, reso1=10, env1=25, fa=1, fd=900, fs=20, fr=400, aa=1, ad=1400, as_=40, ar=500,
           velenv=50, velamp=50, chmix=20, rvmix=15)
CORD = mix(NAPPE_H, o1saws=5, o1spread=28, aa=600, ar=1800, cutoff=2800, l2cut=12, l2rate=0.2, chmix=45)
CUIV = mix(HYPER, o1saws=3, o1spread=15, cutoff=900, reso1=12, env1=55, fa=60, fd=600, fs=45, fr=300, aa=40, ad=800, as_=85, ar=300,
           satcurve=2, vol=62, rvmix=15)
ACIDE = mix(BASE, voices=1, glide=70, f1mode=4, cutoff=450, reso1=75, env1=70, fd=260, fs=8, ad=400, as_=60, ar=100,
            satcurve=4, vol=72, dlsend=20, dltime=5)
EFFET = mix(NAPPE, rvmix=45, dlsend=30, dlfb=50)


def build():
    b = Bank("titane")
    add = b.add
    for nm, kw in [
        ("Nappe hyper large", {}), ("Nappe hyper sombre", dict(cutoff=900, reso1=25)), ("Nappe hyper 5 scies", dict(o1saws=5, o1spread=25)),
        ("Nappe hyper qui s'ouvre", dict(cutoff=600, env1=45, fa=4000, fd=6000, fs=80)), ("Nappe hyper et quinte", dict(o2lvl=50, o2semi=7, o2detune=10)),
        ("Nappe hyper échelle", dict(f1mode=4, cutoff=1200, reso1=40, l2cut=20, l2rate=0.1)), ("Nappe hyper respirante", dict(l3dest=3, l3amt=50, l3rate=0.1)),
        ("Nappe hyper unisson", dict(unison=1, unidetune=12, o1spread=30)), ("Nappe hyper octave", dict(o3lvl=55, o3semi=-12, o3shape=0)),
        ("Nappe hyper saturée", dict(satcurve=2, vol=65, cutoff=2000)), ("Nappe hyper SPLIT", dict(routing=3, o2lvl=60, o2shape=60, unipan=90, fbal=50, f2mode=1, cut2=30)),
    ]:
        add(nm, PAD, mix(NAPPE_H, **kw))
    for nm, kw in [
        ("Nappe de table", {}), ("Table orgue", dict(o1wave=23, o1index=10, l1idx=15)), ("Table formants", dict(o1wave=11, o1index=50, l1idx=45, l1rate=0.07)),
        ("Table cloches lentes", dict(o1wave=33, o1index=0, envidx=40, l1idx=0, fa=2000, fd=5000)), ("Table creuse", dict(o1wave=41, o1index=40, l1idx=35, l1rate=0.2)),
        ("Table impulsions", dict(o1wave=49, o1index=30, l1idx=40, l1rate=0.15)), ("Table double", dict(o2mode=1, o2wave=23, o2index=30, o2lvl=60, o2detune=12)),
        ("Table qui monte", dict(envidx=70, fa=4000, fd=6000, fs=100, l1idx=0)), ("Table synchro figée", dict(o1wave=57, o1index=20, l1idx=30, l1rate=0.1)),
        ("Table anneau", dict(o2lvl=30, o2semi=7, ring=40, o2detune=4)),
    ]:
        add(nm, PAD, mix(NAPPE_T, **kw))
    for nm, kw in [
        ("Nappe de formants", {}), ("Formants voix a", dict(o1wave=62, o1formant=15)), ("Formants chœur grave", dict(o1formant=8, o3lvl=40, o3semi=-12)),
        ("Formants qui parlent", dict(l3amt=60, l3rate=0.3, l3shape=1)), ("Formants cuivrés", dict(o1wave=61, o1formant=30, cutoff=2200)),
        ("Formants verre", dict(o1wave=36, o1formant=40, rvmix=50)), ("Formants hyper", dict(o2lvl=40, o2detune=14, unison=1)),
    ]:
        add(nm, PAD, mix(NAPPE_F, **kw))
    for nm, kw in [
        ("Basse échelle", {}), ("Basse échelle 12 dB", dict(f1mode=5, reso1=45)), ("Basse hyper", dict(o1mode=1, o1saws=3, o1spread=12, cutoff=500)),
        ("Basse table", dict(o1mode=2, o1wave=41, envidx=40, cutoff=700)), ("Basse formants qui mord", dict(o1mode=3, o1wave=50, o1formant=5, envidx=55, cutoff=800)),
        ("Basse anneau", dict(o2lvl=40, o2semi=7, ring=35, cutoff=600)), ("Basse redressée", dict(satcurve=7, vol=70, cutoff=500)),
        ("Basse bits", dict(satcurve=8, vol=72, cutoff=900)), ("Basse offbeat titane", dict(fd=200, fs=0, ad=260, as_=0, cutoff=420)),
        ("Basse psy roulée titane", dict(fd=140, fs=0, ad=170, as_=0, env1=65, satcurve=4, vol=70)), ("Sous-basse titane", dict(o1shape=-100, o1wave=1, sub=70, cutoff=200, env1=10, satcurve=1)),
        ("Basse reese titane", dict(o1mode=1, o1saws=2, o1spread=18, o1sidemix=100, f1mode=0, cutoff=700, reso1=20, env1=10, fd=900, fs=70, ad=900, as_=100, ar=250, l2cut=15, l2rate=0.25)),
    ]:
        add(nm, BASS, mix(BASSE, **kw))
    for nm, kw in [
        ("Acide titane", {}), ("Acide échelle 12", dict(f1mode=5)), ("Acide redressé", dict(satcurve=7, vol=78)), ("Acide table", dict(o1mode=2, o1wave=41, o1index=20, envidx=40)),
        ("Acide bits", dict(satcurve=8, vol=75)),
    ]:
        add(nm, ACID, mix(ACIDE, **kw))
    for nm, kw in [
        ("Lead titane", {}), ("Lead hyper 9", dict(o1saws=9, o1spread=30, unison=1)), ("Lead trance titane", dict(o1saws=7, o1spread=28, dlsend=35, rvmix=25)),
        ("Lead échelle", dict(f1mode=4, cutoff=1500, reso1=55, env1=50)), ("Lead formants", dict(o1mode=3, o1wave=62, o1formant=35, l3dest=2, l3amt=30, l3rate=5)),
        ("Lead table", dict(o1mode=2, o1wave=17, o1index=30, l1idx=25, l1rate=4)), ("Lead synchro titane", dict(o1mode=0, o2lvl=80, o1lvl=0, o2sync=1, o2semi=12, l3dest=0, l3amt=0)),
        ("Lead FM titane", dict(o1mode=0, o2lvl=70, fmamt=40, o2semi=12)), ("Lead psy titane", dict(o1mode=0, o1shape=40, o1pw=30, routing=1, cutoff=1100, reso1=60, env1=60, fd=300, fs=15, satcurve=4, vol=72, dltime=5)),
        ("Lead bits", dict(satcurve=8, vol=70)), ("Lead goa titane", dict(o1mode=2, o1wave=45, o1index=10, routing=1, reso1=50, env1=50, satcurve=4, vol=70, dlsend=35)),
    ]:
        add(nm, LEAD, mix(LEAD_, **kw))
    for nm, kw in [
        ("Pluck titane", {}), ("Pluck hyper", dict(o1mode=1, o1saws=5, o1spread=25, envidx=0)), ("Pluck formants", dict(o1mode=3, o1wave=62, o1formant=40, envidx=50)),
        ("Pluck échelle", dict(f1mode=4, reso1=45, env1=60)), ("Pluck trance titane", dict(o1mode=1, o1saws=7, o1spread=25, envidx=0, unison=1, dlsend=38)),
        ("Pluck cristal", dict(o1wave=36, envidx=70, rvmix=35)), ("Pluck bits", dict(satcurve=8, vol=68)),
    ]:
        add(nm, PLUCK, mix(PLK, **kw))
    for nm, kw in [
        ("Orgue titane", dict(env1=0, as_=100, ad=100, ar=150, o1index=0)), ("Clavier de table", {}), ("Clavier formants", dict(o1mode=3, o1wave=61, o1formant=20)),
        ("Cloches titane", dict(o1wave=33, o1index=40, as_=0, ad=1800, ar=1500, rvmix=30)), ("Clavier anneau", dict(o2lvl=40, o2semi=12, ring=30)),
        ("Stab hyper", dict(o1mode=1, o1saws=7, o1spread=30, cutoff=1200, env1=60, fd=220, fs=0, ad=400, as_=0, satcurve=3, vol=64, dlsend=35)),
    ]:
        add(nm, KEYS, mix(CLAV, **kw))
    for nm, kw in [("Cordes titane", {}), ("Cordes lentes titane", dict(aa=1500, ar=3000)), ("Cordes de table", dict(o1mode=2, o1wave=48, o1index=20, l1idx=20, l1rate=0.2)),
                   ("Cordes pincées titane", dict(aa=1, as_=0, ad=500, ar=400, env1=40))]:
        add(nm, STR, mix(CORD, **kw))
    for nm, kw in [("Cuivres titane", {}), ("Cuivres formants", dict(o1mode=3, o1wave=61, o1formant=20, envidx=30)), ("Stab cuivré titane", dict(ad=300, as_=0, fd=250, fs=0))]:
        add(nm, BRASS, mix(CUIV, **kw))
    for nm, kw in [("Arpège titane", dict(arp_mode=1, arp_oct=2)), ("Arpège de table", dict(arp_mode=3, arp_oct=2, l1idx=30, l1rate=0.3)),
                   ("Arpège hyper", dict(o1mode=1, o1saws=7, o1spread=25, envidx=0, arp_mode=1, arp_oct=3, dlsend=35)), ("Arpège aléatoire titane", dict(arp_mode=6, arp_oct=2))]:
        add(nm, ARP, mix(PLK, **kw))
    for nm, kw in [
        ("Balayage de table", dict(o1mode=2, o1wave=1, o1index=0, l1idx=100, l1rate=0.05, l1shape=1)), ("Drone formants", dict(o1mode=3, o1wave=62, o1formant=10, l3dest=2, l3amt=80, l3rate=0.03, o3lvl=50, o3semi=-12)),
        ("Bits qui tombent", dict(satcurve=8, vol=95, l2cut=40, l2rate=2)), ("Échantillons broyés", dict(satcurve=9, vol=90, o1mode=1)),
        ("Vent de titane", dict(o1lvl=0, noise=100, f1mode=2, cutoff=900, reso1=60, l2cut=35, l2rate=0.15)), ("Anneau métallique", dict(o2lvl=60, o2semi=19, o2detune=30, ring=80, rvmix=55)),
        ("Sirène hyper", dict(o1mode=1, l3dest=0, l3amt=60, l3rate=0.5, l3shape=1)), ("Montée titane", dict(o1mode=1, o1saws=9, cutoff=400, env1=80, fa=3000, fd=6000, fs=100, aa=1500, vol=60)),
    ]:
        add(nm, FX, mix(EFFET, **kw))
    return b
