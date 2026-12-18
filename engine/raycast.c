static int get(int x, int y, int z) { return bloco(x, y, z); }

/* DDA: retorna o bloco atingido, a distancia, a face e a celula anterior */
static int cast(const float o[3], const float d[3], float max, int hit[3], int prev[3], int *face, float *dist) {
    int c[3], s[3], i, a, b; float n[3], dl[3], t = 0;
    for (i = 0; i < 3; i++) {
        c[i] = (int)floorf(o[i]);
        s[i] = d[i] < 0 ? -1 : 1;
        dl[i] = fabsf(d[i]) < 1e-5f ? 1e9f : 1.0f / fabsf(d[i]);
        n[i] = (d[i] < 0 ? o[i] - c[i] : c[i] + 1 - o[i]) * dl[i];
    }
    while (t < max) {
        a = n[0] < n[1] ? (n[0] < n[2] ? 0 : 2) : (n[1] < n[2] ? 1 : 2);
        for (i = 0; i < 3; i++) prev[i] = c[i];
        c[a] += s[a]; t = n[a]; n[a] += dl[a];
        b = get(c[0], c[1], c[2]);
        if (b && b != 614 && !(b == 620 && get((int)floorf(o[0]), (int)floorf(o[1]), (int)floorf(o[2])) == 620) && t < max) {
            for (i = 0; i < 3; i++) hit[i] = c[i];
            *face = a; *dist = t; return b;
        }
    }
    return 0;
}

static void direction(const Player *p, float sx, float sy, float d[3]) {
    float cy = cosf(p->yaw), sn = sinf(p->yaw), cp = cosf(p->pitch), sp = sinf(p->pitch);
    float fwd = cp - sy * sp;
    d[0] = sn * fwd + cy * sx;
    d[1] = sp + sy * cp;
    d[2] = cy * fwd - sn * sx;
}

