/* mundo infinito: pedacos de 16x16 gerados pela semente + lista de alteracoes */
#define MAXED 20000
typedef struct { int cx, cz, ok; unsigned short b[16][H][16]; } Pedaco;
typedef struct { int x, z; unsigned char y; unsigned short b; } Edicao;
static Pedaco cache[8][8];
static Edicao edits[MAXED];
static int nedit = 0;

static unsigned mistura(int x, int z, int sal) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)z * 668265263u + (unsigned)(seed + sal * 7919) * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static int chao(int v, int n) { return v >= 0 ? v / n : -((-v + n - 1) / n); }
static float ruido(int x, int z, int esc, int sal) {
    int gx = chao(x, esc), gz = chao(z, esc);
    float fx = (x - gx * esc) / (float)esc, fz = (z - gz * esc) / (float)esc;
    float a = mistura(gx, gz, sal) % 1000, b = mistura(gx + 1, gz, sal) % 1000;
    float c = mistura(gx, gz + 1, sal) % 1000, d = mistura(gx + 1, gz + 1, sal) % 1000;
    fx = fx * fx * (3 - 2 * fx); fz = fz * fz * (3 - 2 * fz);
    return ((a + (b - a) * fx) * (1 - fz) + (c + (d - c) * fx) * fz) / 1000.0f;
}
/* 0 planicie, 1 floresta, 2 deserto, 3 neve, 4 montanha, 5 cogumelos, 6 basalto */
static int bioma(int x, int z) {
    float t = ruido(x, z, 96, 1), u = ruido(x, z, 80, 2);
    if (ruido(x, z, 112, 3) > .68f) return 4;
    if (t < .32f) return 3;
    if (t > .66f) return u < .5f ? 2 : 6;
    return u > .7f ? 5 : u > .48f ? 1 : 0;
}
static int altura(int x, int z) {
    float m = ruido(x, z, 112, 3) - .5f;
    int h = 6 + (int)(ruido(x, z, 24, 4) * 5 + (m > 0 ? m * 18 : 0));
    return h > H - 8 ? H - 8 : h;
}
static void gera(Pedaco *p, int cx, int cz) {
    static const int topo[7] = {1, 1, 4, 11, 3, 2, 17}, sub[7] = {2, 2, 18, 2, 3, 2, 17};
    int i, j, y, x, z, gx, gz, dx, dz, x0 = cx * 16, z0 = cz * 16;
    for (i = 0; i < 16; i++)
        for (j = 0; j < 16; j++) {
            int h, bi; x = x0 + i; z = z0 + j; h = altura(x, z); bi = bioma(x, z);
            for (y = 0; y < H; y++) {
                int b = y > h ? 0 : y == h ? (bi == 4 && h > 13 ? 11 : topo[bi]) : y > h - 3 ? sub[bi] : 3;
                if (b == 3) {
                    int r = mistura(x, z, 100 + y) % 101;
                    if (r < 5) b = 13; else if (r < 9) b = 14; else if (r < 11 && y < 6) b = 15;
                    else if (r < 13 && y < 4) b = 16; else if (r < 17) b = 25; else if (r < 19 && y < 6) b = 26; else if (r < 21 && y < 8) b = 27;
                    else if (y < 2) b = 24;
                }
                p->b[i][y][j] = b;
            }
            if (bi == 5 && mistura(x, z, 5) % 23 == 0) p->b[i][h + 1][j] = 23;
            if (x > 19000) { /* ultimo mundo: arena do chefe */
                int pilar = (x & 7) == 0 && (z & 7) == 0;
                for (y = 0; y < H; y++) p->b[i][y][j] = y < 8 ? 3 : y == 8 ? 24 : pilar && y < 13 ? (y == 12 ? 606 : 17) : 0;
            } else if (ruido(x, z, 128, 30) < .3f) { /* mar */
                for (y = 3; y < H; y++) p->b[i][y][j] = y == 3 ? 4 : y <= 6 ? 620 : 0;
            } else { /* cavernas, algumas com entrada e bau */
                int teto = ruido(x, z, 40, 41) > .75f ? h + 1 : h - 2;
                for (y = 2; y < teto; y++) if (ruido(x + y * 13, z - y * 11, 9, 20) > .68f) p->b[i][y][j] = 0;
                if (!p->b[i][2][j] && mistura(x, z, 40) % 61 == 0) p->b[i][2][j] = 617;
            }
        }
    /* arvores: no maximo uma por celula de 7x7, podendo cruzar pedacos */
    for (gx = chao(x0 - 2, 7); gx <= chao(x0 + 17, 7); gx++)
        for (gz = chao(z0 - 2, 7); gz <= chao(z0 + 17, 7); gz++) {
            int tx = gx * 7 + mistura(gx, gz, 6) % 7, tz = gz * 7 + mistura(gx, gz, 7) % 7;
            int bi = bioma(tx, tz), h = altura(tx, tz) + 1, ch = bi == 1 ? 80 : bi == 0 || bi == 3 ? 15 : 0;
            if ((int)(mistura(gx, gz, 8) % 100) >= ch || tx > 19000 || ruido(tx, tz, 128, 30) < .3f) continue;
            for (dx = -2; dx <= 2; dx++)
                for (dz = -2; dz <= 2; dz++)
                    for (y = h; y < h + 6; y++) {
                        int lx = tx + dx - x0, lz = tz + dz - z0, b = 0;
                        if (lx < 0 || lx > 15 || lz < 0 || lz > 15) continue;
                        if (!dx && !dz && y < h + 4) b = 5;
                        else if (y >= h + 3 && dx * dx + dz * dz + (y - h - 4) * (y - h - 4) <= 5) b = 6;
                        if (b) p->b[lx][y][lz] = b;
                    }
        }
    for (i = 0; i < nedit; i++)
        if (chao(edits[i].x, 16) == cx && chao(edits[i].z, 16) == cz)
            p->b[edits[i].x - x0][edits[i].y][edits[i].z - z0] = edits[i].b;
    p->cx = cx; p->cz = cz; p->ok = 1;
}
static Pedaco *pedaco(int x, int z) {
    int cx = chao(x, 16), cz = chao(z, 16);
    Pedaco *p = &cache[cx & 7][cz & 7];
    if (!p->ok || p->cx != cx || p->cz != cz) gera(p, cx, cz);
    return p;
}
static int bloco(int x, int y, int z) { return y < 0 ? 3 : y >= H ? 0 : pedaco(x, z)->b[x & 15][y][z & 15]; }
static int poe(int x, int y, int z, int b) {
    int i;
    if (y <= 0 || y >= H) return 0;
    for (i = 0; i < nedit; i++) if (edits[i].x == x && edits[i].z == z && edits[i].y == y) break;
    if (i == MAXED) return 0;
    edits[i].x = x; edits[i].z = z; edits[i].y = y; edits[i].b = b;
    if (i == nedit) nedit++;
    pedaco(x, z)->b[x & 15][y][z & 15] = b;
    return 1;
}
static void limpa_cache(void) { memset(cache, 0, sizeof cache); }
static void generate(void) { nedit = 0; nbau = 0; zerado = 0; memset(cama, 0, sizeof cama); limpa_cache(); }

