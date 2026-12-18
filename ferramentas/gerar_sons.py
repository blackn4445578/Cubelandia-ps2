# Sons e musicas originais (substitui os de gerar.py). Rode na pasta do projeto.
import math, random, array
R = 22050
def salva(nome, a): open('sons/' + nome, 'wb').write(array.array('h', [max(-32000, min(32000, int(v))) for v in a]).tobytes())
def efeito(n, f0, f1, ruido, dur, vol=9000, vib=0, suave=1):
    rnd = random.Random(n); a = []; fase = 0; N = int(dur * R); ant = 0
    for k in range(N):
        p = k / N
        fase += 6.2832 * (f0 + (f1 - f0) * p + vib * math.sin(k * 6.2832 * 14 / R)) / R
        ant += (rnd.uniform(-1, 1) - ant) * suave
        a.append(vol * min(1, k / 200) * (1 - p) * ((1 - ruido) * math.sin(fase) + ruido * ant))
    salva('SOM%d.RAW' % n, a)
# materiais: pedra, terra, madeira, folhas, areia, neve/gelo
mat = [(220, 90, .7, .8), (110, 60, .75, .25), (320, 140, .35, .9), (900, 700, .95, .9), (400, 200, .97, .35), (1400, 900, .85, .6)]
for i, (f0, f1, r, s) in enumerate(mat):
    efeito(9 + i, f0, f1, r, .22, 9000, 0, s)
    efeito(15 + i, f0 * .8, f1 * .8, r, .08, 4000, 0, s)
# vozes das 9 criaturas
for i, (f0, f1, r, d, v) in enumerate([(380, 330, .05, .3, 60), (180, 260, .25, .25, 20), (1100, 1500, 0, .15, 80), (800, 1200, 0, .12, 0),
        (140, 100, .15, .3, 10), (90, 70, .3, .3, 15), (300, 60, .6, .3, 40), (500, 250, .1, .3, 120), (60, 200, .5, .3, 5)]):
    efeito(21 + i, f0, f1, r, d, 6000, v)
efeito(30, 500, 1200, 0, .14, 7000)
efeito(31, 300, 120, .9, .25, 8000, 0, .5)   # mergulho
efeito(32, 200, 260, .85, .18, 5000, 0, .4)  # braçada
# 8 trilhas com acordes, baixo, melodia, percussao e eco (numpy)
import numpy as np
esc = [0, 2, 4, 7, 9, 12, 14, 16]
def tom(f, dur, vol, harm=.2, att=.02):
    t = np.arange(int(dur * R)) / R
    return vol * np.minimum(1, t / att) * (1 - t / dur) ** 2 * (np.sin(6.2832 * f * t) + harm * np.sin(12.5664 * f * t))
def pad(f, dur, vol):
    t = np.arange(int(dur * R)) / R
    return vol * np.minimum(1, t / .9) * np.minimum(1, (dur - t) / .9) * (np.sin(6.2832 * f * t) + np.sin(6.2832 * f * 1.004 * t)) / 2
def poe(a, ini, w):
    s = int(ini * R); e = min(len(a), s + len(w))
    if s < len(a): a[s:e] += w[:e - s]
rng = np.random.default_rng(5)
dia = [(261, 70), (220, 84), (196, 66), (247, 96), (175, 100), (165, 62), (294, 90), (147, 58)]
faixas = [(r, b, n % 2, n in (1, 3, 4, 6), .75) for n, (r, b) in enumerate(dia)]
faixas += [(r / 2, b * .7, 1, False, .45) for r, b in dia[1:]]
faixas += [(110, 150, 1, True, .9)]  # chefe
for n, (raiz, bpm, menor, perc, prob) in enumerate(faixas):
    rnd = random.Random(n + 50); seg = 90; a = np.zeros(R * seg + R); beat = 60.0 / bpm
    prog = [0, 8, 3, 10] if menor else [0, 5, 7, 3]; tri = [0, 3, 7] if menor else [0, 4, 7]
    g = 3; t = 0.0; c = 0
    while t < seg:
        base = raiz * 2 ** (prog[c % 4] / 12); c += 1
        for k in tri: poe(a, t, pad(base * 2 ** (k / 12), beat * 4.2, 2600))
        for b in range(4):
            poe(a, t + b * beat, tom(base / 2, beat * .9, 5200, .3))
            for h in range(2):
                g = max(0, min(7, g + rnd.choice([-2, -1, -1, 1, 1, 2])))
                if rnd.random() < prob: poe(a, t + (b + h * .5) * beat, tom(base * 2 ** (esc[g] / 12), beat * 1.4, 3800, .25))
            if perc:
                k_ = np.arange(int(.18 * R)) / R
                poe(a, t + b * beat, 7000 * np.sin(6.2832 * (55 * k_ + 60 * (1 - np.exp(-k_ * 30)) / 30)) * np.exp(-k_ * 18))
                h_ = np.arange(int(.05 * R))
                poe(a, t + (b + .5) * beat, 1800 * rng.uniform(-1, 1, len(h_)) * np.exp(-h_ / R * 70))
        t += beat * 4
    for d, v in ((int(.31 * R), .3), (int(.62 * R), .15)): a[d:] += a[:-d] * v
    a = a / max(1, np.abs(a).max()) * 21000
    open('musica/MUS%d.RAW' % (n + 1), 'wb').write(a[:R * seg].astype(np.int16).tobytes())
