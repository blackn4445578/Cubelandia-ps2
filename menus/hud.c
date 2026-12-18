static void bar(GSGLOBAL *gs, float x, float y, int v, u64 c) {
    int i;
    for (i = 0; i < (v + 1) / 2; i++) gsKit_prim_sprite(gs, x + i * 10, y, x + i * 10 + 8, y + 9, 3, c);
}

static void hud(GSGLOBAL *gs, const Player *p, int left, int top, int w, int h) {
    char a[64]; int i, m = 0, n, first;
    int s2 = (w - 20) / 9 > 30 ? 30 : (w - 20) / 9, x0 = left + (w - 9 * s2) / 2, y0 = top + h - s2 - 6, q;
    for (q = 0; q < 9; q++) { /* barra rapida */
        float x = x0 + q * s2;
        gsKit_prim_sprite(gs, x - (q == p->hsel ? 2 : 0), y0 - (q == p->hsel ? 2 : 0), x + s2 + (q == p->hsel ? 1 : -1), y0 + s2 + (q == p->hsel ? 2 : 0), 3,
                          q == p->hsel ? GS_SETREG_RGBAQ(255,255,255,0x80,0) : GS_SETREG_RGBAQ(15,15,20,0x80,0));
        gsKit_prim_sprite(gs, x + 2, y0 + 2, x + s2 - 2, y0 + s2 - 2, 4, GS_SETREG_RGBAQ(70,70,85,0x80,0));
        if (!p->hot[q]) continue;
        gsKit_prim_sprite(gs, x + 5, y0 + 5, x + s2 - 5, y0 + s2 - 5, 5, GS_SETREG_RGBAQ(col[p->hot[q]][0], col[p->hot[q]][1], col[p->hot[q]][2], 0x80, 0));
        if (!creative) { snprintf(a, sizeof a, "%d", p->inv[p->hot[q]]); text(gs, x + 3, y0 + s2 - 11, 2, a, 0); }
    }
    if (p->hot[p->hsel] && !p->craft) text(gs, x0, y0 - (creative ? 14 : 28), 2, names[p->hot[p->hsel]], 0);
    snprintf(a, sizeof a, "DIA %d", world_time / 14400 + 1);
    text(gs, left + w - 70, top + 10, 2, a, 0);
    if (p->venceu) text(gs, left + 12, top + h / 3, 3, "VOCE ZEROU O MUNDO", 1);
    if (p->x > 19000 && ent[0].type == 9 && ent[0].hp > 0) { snprintf(a, sizeof a, "CHEFE %d", ent[0].hp); text(gs, left + w / 2 - 40, top + 30, 3, a, 1); }
    if (p->combo > 1) { snprintf(a, sizeof a, "COMBO %d", p->combo); text(gs, left + w - 110, top + h / 3, 3, a, 1); }
    if (creative && p->craft != 2) return;
    if (!creative) bar(gs, x0, y0 - 14, p->hp, GS_SETREG_RGBAQ(220,40,50,0x80,0));
    if (!creative) bar(gs, x0 + 9 * s2 - 50, y0 - 14, p->food, GS_SETREG_RGBAQ(230,150,40,0x80,0));
    if (!creative && p->mine) gsKit_prim_sprite(gs, left + w / 2 - 25, top + h / 2 + 10, left + w / 2 - 25 + p->mine / 6, top + h / 2 + 14, 3,
                                   GS_SETREG_RGBAQ(255,255,255,0x80,0));
    if (!p->craft || (creative && p->craft != 2)) return;
    if (p->craft == 2) { /* inventario em grade, com barra rapida */
        int it[700], n = lista(p, it), per = creative ? 45 : 27, pag = n ? p->cur / per : 0, pags = (n + per - 1) / per, j, linhas = creative ? 5 : 3;
        int sl = (w - 30) / 9, sl2 = (h - 80) / (linhas + 2);
        if (sl2 < sl) sl = sl2;
        if (sl > 40) sl = 40;
        float ox = left + (w - 9 * sl) / 2, oy = top + 28;
        gsKit_prim_sprite(gs, left + 4, top + 4, left + w - 4, top + h - 4, 3, GS_SETREG_RGBAQ(35,35,50,0x80,0));
        text(gs, left + 14, top + 10, 2, !creative ? "INVENTARIO" : !n ? "" : it[pag * per] <= 27 ? "BLOCOS" : it[pag * per] < 604 ? "DECORATIVOS" : "SISTEMAS", 1);
        for (j = 0; j < per; j++) {
            int idx = pag * per + j; float x = ox + (j % 9) * sl, y = oy + (j / 9) * sl;
            gsKit_prim_sprite(gs, x + 1, y + 1, x + sl - 1, y + sl - 1, 4, GS_SETREG_RGBAQ(75,75,92,0x80,0));
            if (idx >= n) continue;
            if (idx == p->cur) gsKit_prim_sprite(gs, x - 1, y - 1, x + sl + 1, y + sl + 1, 3, GS_SETREG_RGBAQ(255,255,255,0x80,0));
            gsKit_prim_sprite(gs, x + 4, y + 4, x + sl - 4, y + sl - 4, 5, GS_SETREG_RGBAQ(col[it[idx]][0], col[it[idx]][1], col[it[idx]][2], 0x80, 0));
            if (!creative) { snprintf(a, sizeof a, "%d", p->inv[it[idx]]); text(gs, x + 3, y + sl - 11, 2, a, 0); }
        }
        float hy = oy + linhas * sl + 8;
        for (j = 0; j < 9; j++) {
            float x = ox + j * sl;
            gsKit_prim_sprite(gs, x - (j == p->hsel), hy - (j == p->hsel), x + sl + (j == p->hsel), hy + sl + (j == p->hsel), 3, j == p->hsel ? GS_SETREG_RGBAQ(255,220,60,0x80,0) : GS_SETREG_RGBAQ(15,15,20,0x80,0));
            gsKit_prim_sprite(gs, x + 1, hy + 1, x + sl - 1, hy + sl - 1, 4, GS_SETREG_RGBAQ(60,60,75,0x80,0));
            if (p->hot[j]) gsKit_prim_sprite(gs, x + 4, hy + 4, x + sl - 4, hy + sl - 4, 5, GS_SETREG_RGBAQ(col[p->hot[j]][0], col[p->hot[j]][1], col[p->hot[j]][2], 0x80, 0));
        }
        if (n) snprintf(a, sizeof a, creative ? "%s" : "%s %d", names[it[p->cur]], p->inv[it[p->cur]]); else snprintf(a, sizeof a, "VAZIO");
        text(gs, left + 14, hy + sl + 6, 2, a, 0);
        if (pags > 1) { /* setas de pagina: L2 e R2 */
            snprintf(a, sizeof a, "L2  PAG %d/%d  R2", pag + 1, pags);
            text(gs, left + w - 14 - 4 * 2 * (int)strlen(a), hy + sl + 6, 2, a, 1);
            for (j = -2; j <= 2; j++) {
                float len = (3 - (j < 0 ? -j : j)) * 3;
                gsKit_prim_sprite(gs, left + w - 24 - len, top + 14 + j * 3, left + w - 24, top + 17 + j * 3, 5, GS_SETREG_RGBAQ(255,255,255,0x80,0));
            }
        }
        return;
    }
    n = need(p, &m); first = p->sel < 4 ? 0 : p->sel - 3;
    gsKit_prim_sprite(gs, left + 8, top + 30, left + w - 8, top + 160, 3, GS_SETREG_RGBAQ(20,20,30,0x80,0));
    if (n < 0) snprintf(a, sizeof a, "NIVEL MAXIMO");
    else snprintf(a, sizeof a, "PRECISA %d %s TEM %d", n, names[m], p->inv[m]);
    if (p->sel >= 3 && p->sel <= 10 && !perto_bancada(p)) snprintf(a, sizeof a, "PRECISA DE BANCADA PERTO");
    text(gs, left + 16, top + 38, 2, a, 0);
    snprintf(a, sizeof a, "GRAVETO %d COMIDA %d", p->sticks, p->fruit);
    text(gs, left + 16, top + 56, 2, a, 0);
    for (i = first; i < first + 4; i++) {
        if (i >= NR) break;
        int l = i < 3 || i > 10 ? 0 : i < 7 ? p->tool[i - 3] : p->arm[i - 7];
        snprintf(a, sizeof a, i < 3 || i > 10 ? "%s" : "%s NIVEL %d", rec[i], l);
        text(gs, left + 16, top + 80 + (i - first) * 18, 2, a, i == p->sel);
    }
    if (p->sel == 12) { snprintf(a, sizeof a, "< %s >", names[p->alvo]); text(gs, left + 16, top + 80 + 4 * 18, 2, a, 1); }
}

