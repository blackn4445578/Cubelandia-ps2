static const float ew[10] = {.4f,.4f,.25f,.2f,.45f,.3f,.5f,.4f,.25f,.9f}, eh[10] = {.9f,.7f,.5f,.4f,1.2f,1.8f,.8f,1.1f,1.6f,3.0f};

static float box(const float o[3], const float d[3], float x, float y, float z, float w, float h) {
    float lo[3] = {x - w, y, z - w}, hi[3] = {x + w, y + h, z + w}, t0 = 0, t1 = 99; int i;
    for (i = 0; i < 3; i++) {
        float inv = 1.0f / (fabsf(d[i]) < 1e-5f ? 1e-5f : d[i]), a = (lo[i] - o[i]) * inv, b = (hi[i] - o[i]) * inv;
        if (a > b) { float c = a; a = b; b = c; }
        if (a > t0) t0 = a;
        if (b < t1) t1 = b;
    }
    return t0 <= t1 ? t0 : -1;
}

static const int skin[NP][3][3] = { /* pele, camisa, calca */
    {{235,185,140},{230,120,40},{60,60,90}}, {{150,100,70},{40,160,150},{90,70,50}},
    {{245,205,170},{150,80,190},{50,50,60}}, {{190,135,95},{190,190,60},{40,90,60}}};

/* raio no espaco local do personagem; retorna a parte atingida ou -1 */
static int modelo(const Caixa *c, const float o[3], const float d[3], float x, float y, float z, float yaw, float escala, float *near, int *olho, float passo, float golpe, float queda) {
    float cs = cosf(yaw), sn = sinf(yaw), rx = o[0] - x, rz = o[2] - z, lo[3], ld[3]; int i, k, achou = -1;
    lo[0] = (rx * cs - rz * sn) / escala; lo[1] = (o[1] - y) / escala; lo[2] = (rx * sn + rz * cs) / escala;
    ld[0] = (d[0] * cs - d[2] * sn) / escala; ld[1] = d[1] / escala; ld[2] = (d[0] * sn + d[2] * cs) / escala;
    if (queda != 0) { /* tomba de costas ao morrer */
        float a = cosf(queda), b = sinf(queda), y0 = lo[1], y1 = ld[1];
        lo[1] = y0 * a - lo[2] * b; lo[2] = y0 * b + lo[2] * a;
        ld[1] = y1 * a - ld[2] * b; ld[2] = y1 * b + ld[2] * a;
    }
    for (k = 0; k < 6; k++) {
        float t0 = 0, t1 = *near, dz = 0;
        float lado = c[k].lo[0] < 0 ? 1.0f : -1.0f;
        if (c[k].parte == 2) dz = passo * lado * (c[k].lo[2] > 0 ? -1 : 1);
        if (c[k].parte == 1 && (c[k].hi[0] <= -.24f || c[k].lo[0] >= .24f)) dz = -passo * lado + (lado < 0 ? golpe : 0);
        for (i = 0; i < 3; i++) {
            float inv = 1.0f / (fabsf(ld[i]) < 1e-5f ? 1e-5f : ld[i]), z = i == 2 ? dz : 0, p = (c[k].lo[i] + z - lo[i]) * inv, q = (c[k].hi[i] + z - lo[i]) * inv;
            if (p > q) { float w = p; p = q; q = w; }
            if (p > t0) t0 = p;
            if (q < t1) t1 = q;
        }
        if (t0 > t1) continue;
        *near = t0; achou = c[k].parte;
        float hx = fabsf(lo[0] + ld[0] * t0), hy = lo[1] + ld[1] * t0;
        *olho = achou == 0 && lo[2] + ld[2] * t0 > c[k].hi[2] - .02f && hx > .05f && hx < .18f
                && hy > c[k].hi[1] - .25f && hy < c[k].hi[1] - .12f;
    }
    return achou;
}

static unsigned cg[48][68]; /* cor de cada vertice da grade */
static void render(GSGLOBAL *gs, const Player *all, int me, int left, int top, int cols, int rows) {
    static const int ec[10][3] = {{235,235,225},{235,150,160},{245,215,70},{150,105,60},{120,130,150},{110,50,150},{130,30,30},{60,150,110},{40,40,50},{120,20,160}};
    static const int ac[11][3] = {{0,0,0},{45,120,55},{150,110,60},{160,210,245},{125,125,135},{205,115,70},{235,195,50},{200,200,210},{30,190,100},{210,30,80},{70,220,225}};
    const Player *eu = &all[me];
    Player vista = *eu;
    if (eu->cam) { /* 1: terceira pessoa (atras); 2: de frente */
        float dv[3], s, sinal = eu->cam == 1 ? -1 : 1; int n;
        direction(eu, 0, 0, dv);
        for (n = 1; n <= 7; n++) {
            s = sinal * n * .5f;
            float ex = eu->x + dv[0] * s, ey = eu->y + 1.6f + dv[1] * s, ez = eu->z + dv[2] * s;
            if (get((int)floorf(ex), (int)floorf(ey), (int)floorf(ez))) break;
            vista.x = ex; vista.y = ey - 1.6f; vista.z = ez;
        }
        if (eu->cam == 2) { vista.yaw += 3.14159f; vista.pitch = -eu->pitch; }
    }
    if (eu->combo == 3 && eu->impacto) { /* tremor no golpe final */
        vista.pitch += sinf(world_time * 2.7f) * .004f * eu->impacto;
        vista.yaw += sinf(world_time * 3.9f) * .004f * eu->impacto;
    }
    if (!eu->cam && eu->anda) vista.y += sinf(world_time * (eu->corre ? .5f : .35f)) * (eu->corre ? .09f : .05f);
    if (eu->nada) vista.y += sinf(world_time * .12f) * .12f; /* balanco ao andar */
    if (eu->hurtfx) vista.yaw += sinf(world_time * 4.1f) * .01f * eu->hurtfx;
    const Player *p = &vista;
    int i, j, k, fase = world_time % 14400, light = 100, tarde = 0;
    float anda = sinf(world_time * .3f) * .18f;
    if (fase > 7800) light = fase < 8400 ? 100 - (fase - 7800) * 55 / 600 : fase > 13800 ? 45 + (fase - 13800) * 55 / 600 : 45;
    if ((fase > 7800 && fase < 8400) || fase > 13800) tarde = 35;
    float o[3] = {p->x, p->y + 1.6f, p->z}, luz[16][3];
    int nl = 0;
    for (i = 0; i < nedit && nl < 16; i++)
        if ((edits[i].b == 606 || edits[i].b == 608) && fabsf(edits[i].x - p->x) < 20 && fabsf(edits[i].z - p->z) < 20) {
            luz[nl][0] = edits[i].x + .5f; luz[nl][1] = edits[i].y + .5f; luz[nl][2] = edits[i].z + .5f; nl++;
        }
    float cyw = cosf(p->yaw), syw = sinf(p->yaw), cpt = cosf(p->pitch), spt = sinf(p->pitch);
    float Fv[3] = {syw * cpt, spt, cyw * cpt}, Rv[3] = {cyw, 0, -syw}, Uv[3] = {-syw * spt, cpt, -cyw * spt};
    if (eu->corre) { int q3; for (q3 = 0; q3 < 3; q3++) { Rv[q3] *= 1.15f; Uv[q3] *= 1.15f; } } /* campo de visao abre ao correr */
    int sub = get((int)floorf(o[0]), (int)floorf(o[1]), (int)floorf(o[2])) == 620;
    int vis[NE], nv = 0, ki;
    for (k = 0; k < NE; k++)
        if ((ent[k].hp > 0 || ent[k].morre) && fabsf(ent[k].x - p->x) < 18 && fabsf(ent[k].z - p->z) < 18) vis[nv++] = k;
    float ang = (world_time % 14400) / 14400.0f * 6.2832f, ssol = sinf(ang), csol = cosf(ang);
    for (j = 0; j <= rows; j++)
        for (i = 0; i <= cols; i++) {
            float d[3], t, near = 16.0f, q[3]; int hit[3], prev[3], f, b, r = 110, g = 170, bl = 235;
            { float sx = (i - cols / 2) / (cols / 2.0f), sy = (rows / 2 - j) / (cols / 2.0f);
                d[0] = Fv[0] + sx * Rv[0] + sy * Uv[0]; d[1] = Fv[1] + sy * Uv[1]; d[2] = Fv[2] + sx * Rv[2] + sy * Uv[2]; }
            b = cast(o, d, 16.0f, hit, prev, &f, &t);
            int lf = light;
            if (!b) { /* ceu: degrade, sol, lua e nuvens */
                float sk = d[1] * 1.5f, ln = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                sk = sk < 0 ? 0 : sk > 1 ? 1 : sk;
                r = 150 - (int)(100 * sk); g = 190 - (int)(90 * sk); bl = 240 - (int)(30 * sk);
                float dot = (d[0] * .28f + d[1] * ssol * .96f + d[2] * csol * .96f) / ln;
                if (ssol > 0 && dot > .93f) { int hl = (int)((dot - .93f) * 500); r += hl; g += hl * 7 / 10; } /* brilho do sol */
                if (ssol > 0 && dot > .997f) { r = 255; g = 240; bl = 170; }
                else if (ssol < 0 && -dot > .998f) { r = 230; g = 230; bl = 255; }
                else if (d[1] > .06f) {
                    float t2 = (34 - o[1]) / d[1], cx2 = o[0] + d[0] * t2, cz2 = o[2] + d[2] * t2 + world_time * .03f;
                    if (t2 < 400 && ruido((int)cx2, (int)cz2, 14, 50) > .6f) { r = (r + 255) / 2; g = (g + 255) / 2; bl = (bl + 255) / 2; }
                }
            }
            if (b) {
                near = t;
                if (b == 606 || b == 608) lf = 100;
                else
                    for (k = 0; k < nl; k++) {
                        float ax = o[0] + d[0] * t - luz[k][0], ay = o[1] + d[1] * t - luz[k][1], az = o[2] + d[2] * t - luz[k][2];
                        int v = 100 - (int)((ax * ax + ay * ay + az * az) * 2);
                        if (v > lf) lf = v;
                    }
                for (k = 0; k < 3; k++) q[k] = o[k] + d[k] * t;
                int u = (int)floorf(q[f == 0 ? 2 : 0] * 16), v = (int)floorf(q[f == 1 ? 2 : 1] * 16);
                int c = b, tone;
                if (b == 1 && f != 1 && (v & 15) < 12) c = 2; /* lado da grama mostra terra */
                { int tx = textura(c, u, v); float k2 = t > 5 ? 0 : (5 - t) / 5; /* some a textura ao longe: menos tremor */
                  tone = (100 + (int)((tx - 100) * k2)) * (f == 1 ? 100 : f == 0 ? 82 : 68) / 100; }
                if (((c >= 13 && c <= 16) || (c >= 25 && c <= 27)) && (((u * 37) ^ (v * 91)) & 7) > 2) c = 3; /* minerio salpicado */
                r = col[c][0] * tone / 100; g = col[c][1] * tone / 100; bl = col[c][2] * tone / 100;
            }
            for (ki = 0; ki < nv; ki++) {
                k = vis[ki]; const Ent *e = &ent[k]; int olho = 0, pt;
                if ((e->hp <= 0 && !e->morre) || box(o, d, e->x, e->y, e->z, 1.8f, 3.2f) < 0) continue;
                const Caixa *m = e->type < 5 ? quadrupede : bipede;
                float esc = e->type < 5 ? eh[e->type] / .95f : eh[e->type] / 1.8f;
                esc *= 1 + sinf(world_time * .1f + k) * .03f + (e->flash > 5 ? .15f : 0); /* respiro e impacto */
                pt = modelo(m, o, d, e->x, e->y, e->z, atan2f(e->vx, e->vz), esc, &near, &olho, e->hp > 0 && (e->vx || e->vz) ? anda : 0, 0, e->hp > 0 ? 0 : (45 - e->morre > 20 ? 20 : 45 - e->morre) * .078f);
                if (pt < 0) continue;
                int lit = olho ? 15 : pt == 0 ? 108 : pt == 1 ? 85 : 60;
                r = ec[e->type][0] * lit / 100; g = ec[e->type][1] * lit / 100; bl = ec[e->type][2] * lit / 100;
                if (e->flash) { r = 255; g /= 3; bl /= 3; }
            }
            for (ki = 0; ki < nv; ki++) { /* arma cravada na cabeca */
                k = vis[ki]; const Ent *e = &ent[k]; int parte;
                if (!e->cravada || (e->hp <= 0 && !e->morre)) continue;
                float topo = e->y + eh[e->type] * (e->hp > 0 ? .95f : .3f);
                for (parte = 0; parte < 2; parte++) {
                    t = box(o, d, e->x, topo + parte * .3f, e->z, parte ? .05f : .11f, parte ? .4f : .3f);
                    if (t >= 0 && t < near) { near = t; r = parte ? 130 : 225; g = parte ? 85 : 225; bl = parte ? 45 : 235; }
                }
            }
            for (k = 0; k < NP; k++) {
                const Player *x = &all[k]; int olho = 0, pt;
                if ((k == me && !p->cam) || !x->on || box(o, d, x->x, x->y, x->z, 1.5f, 3.0f) < 0) continue;
                pt = modelo(bipede, o, d, x->x, x->y + (x->nada ? .7f : 0), x->z, x->yaw, 1.0f, &near, &olho, x->nada ? sinf(world_time * .35f) * .5f : !x->ground ? .25f : x->anda ? (x->corre ? anda * 1.7f : anda) : 0, sinf(x->swing * .26f) * .6f, x->nada ? -1.15f : 0);
                if (pt < 0) continue;
                const int *c = x->arm[pt] ? ac[x->arm[pt]] : skin[k][pt];
                r = c[0]; g = c[1]; bl = c[2];
                if (olho) r = g = bl = 30;
            }
            /* luz: entardecer, neblina e clarao de dano */
            r = r * lf / 100 + tarde; g = g * lf / 100; bl = bl * lf / 100;
            if (near > 9) {
                float n = (near - 9) / 7;
                r += (150 * light / 100 + tarde - r) * n; g += (190 * light / 100 - g) * n; bl += (240 * light / 100 - bl) * n;
            }
            if (sub) { r = r * 5 / 10; g = g * 8 / 10; bl = bl * 12 / 10; } /* debaixo da agua */
            if (sombras) { /* "shader": vinheta suave */
                float dxv = (i - cols / 2.0f) / (cols / 2.0f), dyv = (j - rows / 2.0f) / (rows / 2.0f), vg = 1 - .2f * (dxv * dxv + dyv * dyv);
                r = (int)(r * vg); g = (int)(g * vg); bl = (int)(bl * vg);
            }
            if (p->crit > 11) { r += 120; g += 120; bl += 120; if (g > 255) g = 255; if (bl > 255) bl = 255; }
            if (p->hurtfx) { r += 80; g = g * 6 / 10; bl = bl * 6 / 10; }
            if (r > 255) r = 255;
            if (g > 255) g = 255;
            if (bl > 255) bl = 255;
            if (r < 0) r = 0;
            if (g < 0) g = 0;
            if (bl < 0) bl = 0;
            cg[j][i] = ((unsigned)r << 16) | ((unsigned)g << 8) | (unsigned)bl; (void)(
                              GS_SETREG_RGBAQ(r, g, bl, 0x80, 0));
        }
    for (j = 0; j < rows; j++) /* cores se misturam entre os vertices: imagem suave */
        for (i = 0; i < cols; i++) {
            u64 cc[4]; int n2, x0 = left + i * cel, y0 = top + j * cel;
            for (n2 = 0; n2 < 4; n2++) {
                unsigned vv = cg[j + n2 / 2][i + n2 % 2];
                cc[n2] = GS_SETREG_RGBAQ(vv >> 16, (vv >> 8) & 255, vv & 255, 0x80, 0);
            }
            gsKit_prim_quad_gouraud(gs, x0, y0, x0 + cel, y0, x0, y0 + cel, x0 + cel, y0 + cel, 1, cc[0], cc[1], cc[2], cc[3]);
        }
    float cx = left + cols * cel / 2, cy = top + rows * cel / 2;
    gsKit_prim_sprite(gs, cx - 2, cy - 2, cx + 2, cy + 2, 2, GS_SETREG_RGBAQ(255,255,255,0x80,0));
    float cs = cosf(p->yaw), sn = sinf(p->yaw), cp = cosf(p->pitch), sp = sinf(p->pitch);
    for (k = 0; k < 360; k++) {
        const Part *q = &part[k];
        if (q->vida <= 0) continue;
        float vx = q->x - o[0], vy = q->y - o[1], vz = q->z - o[2], z = vx * sn * cp + vy * sp + vz * cs * cp;
        if (z < .4f || z > 14) continue;
        if (z > 10) continue;
        float px = cx + (vx * cs - vz * sn) / z * cols * cel / 2, py = cy - (-vx * sn * sp + vy * cp - vz * cs * sp) / z * cols * cel / 2;
        if (px < left || px > left + cols * cel - 5 || py < top || py > top + rows * cel - 5) continue;
        gsKit_prim_sprite(gs, px, py, px + 5, py + 5, 2, GS_SETREG_RGBAQ(q->r, q->g, q->b, 0x80, 0));
    }
    /* mao ou espada com golpe */
    float u = cols * cel / 80.0f, arco = sinf(p->swing / 12.0f * 3.14159f);
    float bx = left + cols * cel * .75f - arco * u * 10, by = top + rows * cel - u * 6 + arco * u * 4;
    static const int lamina[11][3] = {{0,0,0},{45,120,55},{150,110,60},{160,210,245},{125,125,135},{205,115,70},{235,195,50},{220,220,230},{30,190,100},{210,30,80},{70,220,225}};
    if (p->swing > 3) /* rastro do corte */
        for (k = 0; k < 14; k++) {
            float g2 = -.4f + k * .16f + (12 - p->swing) * .14f, a = p->combo == 2 ? 3.14f - g2 : p->combo == 3 ? g2 + 1.0f : g2, raio = cols * cel * .325f, t = u * (.3f + k * .08f);
            float x = cx + cosf(a) * raio, y = cy + u * 2 - sinf(a) * raio * .7f;
            gsKit_prim_sprite(gs, x, y, x + t, y + t, 2, GS_SETREG_RGBAQ(150 + k * 7, 240, 255, 0x80, 0));
        }
    if (p->impacto) /* estrela de impacto */
        for (k = 0; k < 32; k++) {
            float a = (k % 8) * .785f, raio = u * (11 - p->impacto + k / 8) * .9f, t = u * (4 - k / 8) * .3f;
            float x = cx + cosf(a) * raio, y = cy + sinf(a) * raio;
            gsKit_prim_sprite(gs, x, y, x + t, y + t, 2, GS_SETREG_RGBAQ(255, 255, k / 8 * 60, 0x80, 0));
        }
    if (p->cam) return;
    /* ferramenta na mao: M metal, C cabo (desenhos proprios) */
    static const char *arte[4][9] = {
        {".MMMMM..", "M...MMM.", "....CMM.", "...C..M.", "..C...M.", ".C......", "C.......", "........", ""},
        {"...MM...", "..MMMM..", ".MMMCM..", "..MC....", "..C.....", ".C......", "C.......", "........", ""},
        {".....MM.", "....MMMM", ".....MM.", "....C...", "...C....", "..C.....", ".C......", "C.......", ""},
        {"......MM", ".....MMM", "....MMM.", "...MMM..", ".CMMM...", "..CC....", ".CC.C...", "C.......", ""}};
    int w = p->mao, i2;
    by -= p->vy * u * 14;
    if (p->nada) { bx += sinf(world_time * .35f) * u * 6; by += cosf(world_time * .35f) * u * 3; } /* braçada */
    if (p->corre) by += sinf(world_time * .5f) * u * 2;
    if (p->tool[w])
        for (k = 0; k < 8; k++)
            for (i2 = 0; i2 < 8; i2++) {
                if (arte[w][k][i2] == '.') continue;
                const int *c = arte[w][k][i2] == 'C' ? lamina[2] : lamina[p->tool[w]];
                float x = bx + (i2 - 2) * u * 1.3f, y = by + (k - 5) * u * 1.3f;
                gsKit_prim_sprite(gs, x, y, x + u * 1.3f, y + u * 1.3f, 2, GS_SETREG_RGBAQ(c[0], c[1], c[2], 0x80, 0));
            }
    else
        gsKit_prim_sprite(gs, bx, by, bx + u * 6, by + u * 6, 2, GS_SETREG_RGBAQ(skin[me][0][0], skin[me][0][1], skin[me][0][2], 0x80, 0));
}

