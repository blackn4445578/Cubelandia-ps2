static const char *rec[NR] = {"GRAVETO", "TABUA", "TIJOLO", "PICARETA", "MACHADO", "ENXADA OU PA", "ESPADA", "CAPACETE", "PEITORAL", "CALCA", "BOTAS", "DECORATIVO", "MOVEL OU SISTEMA", "PORTAL"};
static int perto_bancada(const Player *p) {
    int x, y, z;
    for (x = -3; x <= 3; x++)
        for (y = -2; y <= 2; y++)
            for (z = -3; z <= 3; z++)
                if (bloco((int)floorf(p->x) + x, (int)floorf(p->y) + y, (int)floorf(p->z) + z) == 604) return 1;
    return 0;
}
static const int tm[10] = {6, 5, 12, 3, 25, 15, 14, 27, 26, 16}; /* folhas ... diamante */

static int need(const Player *p, int *mat) {
    static const int tc[4] = {3, 3, 1, 2}, qa[4] = {5, 8, 7, 4};
    if (p->sel < 3) { *mat = p->sel == 2 ? 4 : 5; return p->sel == 2 ? 2 : 1; }
    if (p->sel == 11) { *mat = 3; return p->block > 27 && p->block < 604 ? 1 : -1; }
    if (p->sel == 12) { /* sistema: 1 tronco = 4; moveis: cama 3, bau 4, mesa e cadeira 2 */
        *mat = 5; return p->alvo == 616 ? 3 : p->alvo == 617 ? 4 : p->alvo >= 618 && p->alvo <= 619 ? 2 : p->alvo >= 604 && p->alvo <= 615 ? 1 : -1;
    }
    if (p->sel == 13) { *mat = 16; return 3; } /* 1 pedra = 4 do bloco escolhido */
    int l = p->sel < 7 ? p->tool[p->sel - 3] : p->arm[p->sel - 7];
    if (l >= 10) return -1;
    *mat = tm[l]; return p->sel < 7 ? tc[p->sel - 3] : qa[p->sel - 7];
}

static void craft(Player *p) {
    int m, n = need(p, &m), *have;
    if (n < 0 || (p->sel >= 3 && p->sel <= 10 && !perto_bancada(p))) return;
    have = m ? &p->inv[m] : &p->hide;
    if (*have < n || (p->sel >= 3 && p->sel < 7 && p->sticks < 2)) return;
    *have -= n; snd(8);
    if (p->sel == 0) p->sticks += 4;
    else if (p->sel == 1) p->inv[8] += 4;
    else if (p->sel == 2) p->inv[7] += 4;
    else if (p->sel == 13) p->inv[621]++;
    else if (p->sel == 11) p->inv[p->block] += 4;
    else if (p->sel == 12) p->inv[p->alvo] += p->alvo >= 616 ? 1 : 4;
    else if (p->sel < 7) { p->sticks -= 2; p->tool[p->sel - 3]++; p->tdur[p->sel - 3] = 60 * p->tool[p->sel - 3]; }
    else { int a = p->sel - 7; p->arm[a]++; p->adur[a] = 20 * p->arm[a]; }
}

static void hurt(Player *p, int n) {
    int i, pts = p->arm[0] + p->arm[1] + p->arm[2] + p->arm[3];
    snd(3); p->hurtfx = 15; n -= n * pts / 50; p->hp -= n < 1 ? 1 : n;
    for (i = 0; i < 4; i++) if (p->arm[i] && --p->adur[i] <= 0) p->arm[i] = 0;
}

