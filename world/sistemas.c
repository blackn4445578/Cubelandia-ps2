/* bancada, forno e energia (alavanca -> cabo -> lampada/portao) */
/* itens do inventario: criativo mostra todos os blocos; sobrevivencia so os que voce tem */
static int lista(const Player *p, int *it) {
    int k, n = 0;
    for (k = 1; k <= NB; k++) if (creative ? (k <= nblocos || k >= 604) : p->inv[k] > 0) it[n++] = k;
    return n;
}
static const int sisl[13] = {604, 605, 606, 607, 609, 611, 613, 615, 616, 617, 618, 619, 621};
static void hotbar_add(Player *p, int b) {
    int i;
    for (i = 0; i < 9; i++) if (p->hot[i] == b) return;
    for (i = 0; i < 9; i++) if (!p->hot[i]) { p->hot[i] = b; return; }
}
static void energia(void) {
    static const int v[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    int i, k, mudou = 1;
    for (i = 0; i < nedit; i++) {
        Edicao *e = &edits[i];
        if (e->b == 608 || e->b == 610 || e->b == 614) { e->b--; pedaco(e->x, e->z)->b[e->x & 15][e->y][e->z & 15] = e->b; }
    }
    while (mudou)
        for (mudou = 0, i = 0; i < nedit; i++) {
            Edicao *e = &edits[i];
            if (e->b != 607 && e->b != 609 && e->b != 613) continue;
            for (k = 0; k < 6; k++) {
                int n = bloco(e->x + v[k][0], e->y + v[k][1], e->z + v[k][2]);
                if (n == 610 || n == 612) { e->b++; pedaco(e->x, e->z)->b[e->x & 15][e->y][e->z & 15] = e->b; mudou = 1; break; }
            }
        }
}
/* usar o bloco mirado com L2; retorna 1 se usou */
static Player *jog;
static Bau *achar_bau(const int h[3]) {
    int i;
    for (i = 0; i < nbau; i++) if (baus[i].x == h[0] && baus[i].y == h[1] && baus[i].z == h[2]) return &baus[i];
    if (nbau == 64) return 0;
    Bau *c = &baus[nbau++]; c->x = h[0]; c->y = h[1]; c->z = h[2]; c->b = 0; c->n = 0;
    if (h[1] == 2) { static const int premio[4] = {14, 15, 16, 25}; c->b = premio[(h[0] ^ h[2]) & 3]; c->n = 3; } /* tesouro de caverna */
    return c;
}
static void esvaziar(Player *p, Bau *c) { if (c && c->n) { p->inv[c->b] += c->n; c->n = 0; snd(8); } }
static void viajar(float x, float y, float z) {
    int i;
    for (i = 0; i < NP; i++) { jog[i].x = x + i; jog[i].y = y; jog[i].z = z; jog[i].peak = y; jog[i].vy = 0; }
    snd(30);
}
static int usar(Player *p, int b, const int h[3]) {
    int me = p - jog, i;
    if (b == 616) { cama[me][0] = p->x; cama[me][1] = p->y; cama[me][2] = p->z; if (night()) world_time += 14400 - world_time % 14400; snd(30); return 1; }
    if (b == 617) { /* vazio ou mesmo item: guarda; sem item na mao: retira */
        Bau *c = achar_bau(h); int it = p->block;
        if (c && p->inv[it] && (!c->n || c->b == it)) { c->b = it; c->n += p->inv[it]; p->inv[it] = 0; snd(8); }
        else esvaziar(p, c);
        return 1;
    }
    if (b == 621) {
        viajar(AX - 2, 9, AZ - 6); return 1;
    }
    if (b == 622) { viajar(.5f, H - 1, 24.5f); for (i = 0; i < NP; i++) jog[i].venceu = 600; return 1; }
    if (b == 611 || b == 612) { poe(h[0], h[1], h[2], b == 611 ? 612 : 611); energia(); snd(30); return 1; }
    if (b == 604) { if (!creative) p->craft = 1; snd(30); return 1; }
    if (b == 605) { /* forno: tronco vira carvao; areia vira vidro e argila vira tijolo (gastam carvao) */
        int de = p->block, para = de == 5 ? 13 : de == 4 ? 615 : de == 10 ? 7 : 0, gasta = de != 5;
        if (para && p->inv[de] > 0 && (!gasta || p->inv[13] > 0)) { p->inv[de]--; if (gasta) p->inv[13]--; p->inv[para]++; snd(8); }
        return 1;
    }
    return 0;
}

