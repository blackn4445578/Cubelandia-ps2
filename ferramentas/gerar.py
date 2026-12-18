# Gera musicas, sons e texturas originais (rode na pasta do projeto)
import math, random, array
R = 22050
def salva(nome, a): open('sons/' + nome, 'wb').write(array.array('h', [max(-32000, min(32000, int(v))) for v in a]).tobytes())
for n, (raiz, passo, seg) in enumerate([]):
    rnd = random.Random(n + 7); a = [0.0] * (R * seg); esc = [0, 2, 4, 7, 9, 12, 14, 16]; t = 0.0; g = 3; i = 0
    def nota(ini, f, dur, vol):
        s = int(ini * R)
        for k in range(min(int(dur * R), len(a) - s)):
            x = k / R; e = min(1, x * 30) * (1 - x / dur) ** 2
            a[s + k] += vol * e * (math.sin(6.2832 * f * x) + .25 * math.sin(12.5664 * f * x))
    while t < seg:
        g = max(0, min(7, g + rnd.choice([-2, -1, -1, 1, 1, 2])))
        if rnd.random() > .2: nota(t, raiz * 2 ** (esc[g] / 12), passo * 2.5, 5000)
        if i % 8 == 0: nota(t, raiz / 2 * 2 ** (rnd.choice([0, 5, 7]) / 12), passo * 8, 4500)
        t += passo; i += 1
    salva('MUS%d.RAW' % (n + 1), a)
rnd = random.Random(1)
# quebrar, colocar, pular, dano, menu
for n, (f0, f1, ruido, dur) in enumerate([(160, 60, .8, .18), (300, 200, .4, .1), (250, 500, 0, .15), (400, 100, .2, .3), (700, 900, 0, .08), (900, 200, .6, .16), (220, 80, .5, .14), (180, 120, .9, .25), (500, 1100, 0, .2)]):
    a = []; fase = 0; N = int(dur * R)
    for k in range(N):
        fase += 6.2832 * (f0 + (f1 - f0) * k / N) / R
        a.append(9000 * (1 - k / N) * ((1 - ruido) * math.sin(fase) + ruido * rnd.uniform(-1, 1)))
    salva('SOM%d.RAW' % n, a)
def tex(b, x, y):
    n = rnd.randint(-6, 6)
    if b == 1: return 100 + n + (22 if (x * 7 + y * 3) % 11 == 0 else 0) - (22 if (x * 5 + y * 9) % 13 == 0 else 0)
    if b == 2: return 95 + n - (24 if ((x * 3) ^ (y * 5)) % 9 == 0 else 0)
    if b == 3: return 96 + n + (6 if (x // 5 + y // 4) % 2 else 0) - (26 if ((x + y) % 13 == 0 or (abs(x - y) % 11 == 0 and (x * y) % 3 == 0)) else 0)
    if b == 4: return 104 + n // 2 - (10 if (y + int(2 * math.sin(x / 3.0))) % 4 == 0 else 0)
    if b == 5: return 68 + (x % 4) * 9 + n - (18 if (x + y // 6) % 7 == 0 else 0)
    if b == 6: return rnd.choice([58, 82, 104, 128]) + (14 if (x // 2 + y // 2) % 2 else 0)
    if b == 7: return (140 if y % 8 == 0 or (x + y // 8 * 8) % 16 == 0 else 90) + n // 2
    if b == 8: return (58 if y % 5 == 0 else 98) + n // 2 - (30 if (x in (2, 13) and y % 5 == 2) else 0)
    if b in (9, 17): return 92 + n + (18 if ((x // 3) ^ (y // 3)) & 1 else -8)
    if b == 11: return 112 + n // 2 + (20 if (x * 17 + y * 31) % 23 == 0 else 0)
    if b == 12: return 100 + n // 2 + (28 if abs(x - y) % 9 == 0 else 0) - (22 if (x + y) % 15 == 0 else 0)
    if b in (13, 14, 15, 16, 24): return 90 + n + (45 if ((x * 7) ^ (y * 13)) % 7 == 0 else 0)
    if b in (20, 21, 22): return 104 if (x // 2 + y // 2) & 1 else 90
    return 98 + n
t = ',\n'.join('{' + ','.join(str(tex(b, x, y)) for y in range(16) for x in range(16)) + '}' for b in range(25))
open('textures/atlas.h', 'w').write('static const unsigned char atlas[25][256] = {\n' + t + '};\n')
