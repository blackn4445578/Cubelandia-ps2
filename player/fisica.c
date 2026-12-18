static int solid(float x, float y, float z) {
    float dx, dz; int k;
    for (dx = -.25f; dx <= .25f; dx += .5f)
        for (dz = -.25f; dz <= .25f; dz += .5f)
            for (k = 0; k < 3; k++)
                {
                    int q = get((int)floorf(x + dx), (int)floorf(y + k * .85f), (int)floorf(z + dz));
                    if (q && q != 614 && q != 620) return 1;
                }
    return 0;
}

static float axis(int v) { v -= 128; return (v > -40 && v < 40) ? 0 : v / 128.0f; }

static void spawn(Player *p, float x) {
    memset(p, 0, sizeof *p);
    p->x = x; p->z = 24.5f; p->y = H - 1; p->block = 2; p->on = 1; p->old = 0xffff;
    p->hp = p->food = 20;
    p->alvo = 604;
    if (creative) { static const int d[9] = {1, 2, 3, 4, 5, 6, 8, 604, 606}; memcpy(p->hot, d, sizeof d); }
    p->block = p->hot[0];
    while (p->y > 1 && !solid(p->x, p->y - 1, p->z)) p->y -= 1;
    p->peak = p->y;
}

