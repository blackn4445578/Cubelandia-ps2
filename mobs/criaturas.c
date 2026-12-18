static void reset_ents(void) {
    int i;
    for (i = 0; i < NE; i++) { memset(&ent[i], 0, sizeof(Ent)); ent[i].type = i < 8 ? i % 5 : 5 + i % 4; ent[i].cool = 1 + i * 20; }
}

static void ai(Player *pl) {
    int i, j;
    world_time++;
    const Player *arena = 0;
    for (j = 0; j < NP; j++) if (pl[j].on && pl[j].x > 19000) arena = &pl[j];
    if (arena && !zerado && ent[0].type != 9) { Ent c = {AX + .5f, 9, AZ + 8.5f, 0, 0, 9, 120, 0, 0}; ent[0] = c; }
    if (!arena && ent[0].type == 9) { ent[0].type = 0; ent[0].hp = 0; }
    for (i = 0; i < 360; i++)
        if (part[i].vida > 0) {
            Part *q = &part[i]; q->vida--; q->x += q->vx; q->y += q->vy; q->z += q->vz; q->vy -= .008f;
            if (get((int)floorf(q->x), (int)floorf(q->y), (int)floorf(q->z))) { q->y = floorf(q->y) + 1.03f; q->vx = q->vy = q->vz = 0; }
        }
    for (i = 0; i < NE; i++) {
        if (ent[i].morre) ent[i].morre--;
        if (ent[i].cravada) ent[i].cravada--;
    }
    for (i = 0; i < NE; i++) {
        Ent *e = &ent[i]; int foe = e->type >= 5;
        if (e->jorra > 0) { e->jorra--; jorro(e->x, e->y + eh[e->type] * .8f, e->z, world_time + i); }
        if ((arena && e->type != 9) || (e->type == 9 && e->hp <= 0)) { e->hp = 0; continue; }
        if (foe && e->type != 9 && (!night() || creative)) { e->hp = 0; continue; }
        if (e->cool > 0) e->cool--;
        if (e->flash > 0) e->flash--;
        if ((world_time + i * 53) % 400 == 0)
            for (j = 0; j < NP; j++)
                if (pl[j].on && fabsf(pl[j].x - e->x) < 14 && fabsf(pl[j].z - e->z) < 14) { snd(21 + e->type); break; }
        if (e->hp <= 0) {
            if (!e->cool) {
                const Player *q = &pl[0];
                for (j = 1; j < NP; j++) if (pl[j].on && (world_time / 7 + i) % NP == j) q = &pl[j];
                float ang = (world_time * 7 + i * 137) % 628 / 100.0f, dist = 10 + i % 9;
                e->x = q->x + sinf(ang) * dist; e->z = q->z + cosf(ang) * dist; e->y = H - 1;
                while (e->y > 1 && !solid(e->x, e->y - 1, e->z)) e->y -= 1;
                e->hp = foe ? 10 : 6;
            }
            continue;
        }
        {
            int perto = 0;
            for (j = 0; j < NP; j++) if (pl[j].on && fabsf(pl[j].x - e->x) < 40 && fabsf(pl[j].z - e->z) < 40) perto = 1;
            if (!perto) { e->hp = 0; continue; }
        }
        if ((world_time + i * 31) % 120 == 0) { float a = (world_time + i * 97) % 628 / 100.0f; e->vx = sinf(a) * .02f; e->vz = cosf(a) * .02f; }
        if (foe)
            for (j = 0; j < NP; j++) {
                if (!pl[j].on) continue;
                float dx = pl[j].x - e->x, dz = pl[j].z - e->z, l = sqrtf(dx * dx + dz * dz);
                if (l < 12 && l > .1f) { e->vx = dx / l * .035f; e->vz = dz / l * .035f; }
                if (l < 1.1f && fabsf(pl[j].y - e->y) < 1.5f && !e->cool) { hurt(&pl[j], e->type == 9 ? 7 : 4); e->cool = 60; }
            }
        if (!solid(e->x + e->vx, e->y, e->z + e->vz)) { e->x += e->vx; e->z += e->vz; }
        else if (!solid(e->x + e->vx, e->y + 1.05f, e->z + e->vz)) e->y += .2f;
        if (!solid(e->x, e->y - .15f, e->z)) e->y -= .15f;
    }
}

