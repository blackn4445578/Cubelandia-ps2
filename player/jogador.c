static void survive(Player *p) {
    p->tick++;
    if (p->tick % 600 == 0 && p->food > 0) p->food--;
    if (p->tick % 180 == 0) {
        if (p->food >= 16 && p->hp < 20) p->hp++;
        if (p->food == 0 && p->hp > 1) p->hp--;
    }
}

static void update(Player *all, int me) {
    jog = all;
    Player *p = &all[me]; int port = pp[me][0], sl = pp[me][1], i;
    static const int hard[NB + 1] = {0,20,20,90,15,50,8,90,50,20,20,10,40,100,120,120,150,90,70,100,15,15,15,8,300,100,140,140};
    static const int kind[NB + 1] = {-1,2,2,0,2,1,-1,0,1,2,2,2,0,0,0,0,0,0,0,0,-1,-1,-1,-1,0};
    struct padButtonStatus s; unsigned now, press;
    if (padGetState(port, sl) != PAD_STATE_STABLE || !padRead(port, sl, &s)) return;
    now = remapear(0xffff ^ s.btns); press = now & ~p->old; p->old = now;
    if ((s.mode >> 4) != 7) s.ljoy_h = s.ljoy_v = s.rjoy_h = s.rjoy_v = 128;
    if (!creative) survive(p);
    if (p->swing) p->swing--;
    if (p->hurtfx) p->hurtfx--;
    if (p->impacto) p->impacto--;
    if (press & PAD_TRIANGLE) p->craft = p->craft == 2 ? 0 : 2;
    if (press & PAD_SQUARE) p->craft = p->craft == 1 ? 0 : 1;
    if (p->toque) p->toque--;
    if (p->venceu) p->venceu--;
    if (p->crit) p->crit--;
    if (p->janela) p->janela--; else p->combo = 0;
    if (p->craft) {
        if (p->craft == 1) {
            if (press & PAD_UP) p->sel = (p->sel + NR - 1) % NR;
            if (press & PAD_DOWN) p->sel = (p->sel + 1) % NR;
            if (p->sel == 12 && (press & (PAD_LEFT | PAD_RIGHT))) {
                int k = 0;
                while (k < 13 && sisl[k] != p->alvo) k++;
                p->alvo = sisl[(k + ((press & PAD_RIGHT) ? 1 : 12)) % 13];
            }
        } else {
            int it[700], n = lista(p, it), per = creative ? 45 : 27;
            if (press & PAD_R1) { p->hsel = (p->hsel + 1) % 9; p->block = p->hot[p->hsel]; }
            if (press & PAD_L1) { p->hsel = (p->hsel + 8) % 9; p->block = p->hot[p->hsel]; }
            if (n) {
                if (p->cur >= n) p->cur = 0;
                if (press & PAD_RIGHT) p->cur = (p->cur + 1) % n;
                if (press & PAD_LEFT) p->cur = (p->cur + n - 1) % n;
                if (press & PAD_DOWN) p->cur = (p->cur + 9) % n;
                if (press & PAD_UP) p->cur = ((p->cur - 9) % n + n) % n;
                if (press & PAD_R2) p->cur = (p->cur / per * per + per) % n;
                if (press & PAD_L2) p->cur = p->cur >= per ? (p->cur / per - 1) * per : (n - 1) / per * per;
                if (press & PAD_CROSS) { p->hot[p->hsel] = it[p->cur]; p->block = it[p->cur]; snd(30); }
            }
            if (press & PAD_CIRCLE) p->craft = 0;
        }
        if ((press & PAD_CROSS) && p->craft == 1 && !creative) craft(p);
        now = press = 0;
        s.ljoy_h = s.ljoy_v = s.rjoy_h = s.rjoy_v = 128;
    }
    p->yaw += axis(s.rjoy_h) * .07f;
    p->pitch -= axis(s.rjoy_v) * .05f;
    if (p->pitch > 1.3f) p->pitch = 1.3f;
    if (p->pitch < -1.3f) p->pitch = -1.3f;
    float vel = (now & PAD_L3) ? .18f : (now & PAD_CIRCLE) && !p->voa ? .05f : .12f;
    float f = -axis(s.ljoy_v) * vel, side = axis(s.ljoy_h) * vel;
    if (press & (PAD_R3 | PAD_DOWN)) p->cam = (p->cam + 1) % 3;
    p->anda = f != 0 || side != 0;
    if ((now & PAD_R2) && !p->swing) { p->swing = 12; snd(5); }
    float nx = p->x + sinf(p->yaw) * f + cosf(p->yaw) * side;
    float nz = p->z + cosf(p->yaw) * f - sinf(p->yaw) * side;
    if (!solid(nx, p->y, p->z)) p->x = nx;
    if (!solid(p->x, p->y, nz)) p->z = nz;
    if (creative && (press & PAD_CROSS)) { if (p->toque) p->voa = !p->voa; p->toque = 18; }
    if (!creative) p->voa = 0;
    if (p->voa) p->vy = (now & PAD_CROSS) ? .15f : (now & PAD_CIRCLE) ? -.15f : 0;
    else if (get((int)floorf(p->x), (int)floorf(p->y + .5f), (int)floorf(p->z)) == 620) { p->vy = (now & PAD_CROSS) ? .09f : -.04f; p->peak = p->y; }
    else {
        if ((press & PAD_CROSS) && p->ground) { p->vy = .22f; snd(2); }
        p->vy -= .016f;
    }
    if (p->vy < -.4f) p->vy = -.4f;
    { /* agua: mergulho, nado e corrida */
        int ag = get((int)floorf(p->x), (int)floorf(p->y + .8f), (int)floorf(p->z)) == 620;
        if (ag && !p->naagua) snd(31);
        p->naagua = ag; p->nada = ag && !creative;
        if (ag && world_time % 14 == me) bolha(p->x, p->y + 1.5f, p->z);
        if (p->nada && p->anda && world_time % 24 == me * 3) snd(32);
        p->corre = (now & PAD_L3) && p->anda && !ag;
    }
    p->ground = 0;
    if (!solid(p->x, p->y + p->vy, p->z)) p->y += p->vy;
    else { if (p->vy < 0) { p->ground = 1; p->y = floorf(p->y + p->vy) + 1; } p->vy = 0; }
    if (creative || p->y > p->peak) p->peak = p->y;
    if (p->ground) {
        int fall = (int)(p->peak - p->y) - 3;
        if (fall > 0) p->hp -= fall;
        p->peak = p->y;
    }
    if (p->hp <= 0) { spawn(p, 20.5f + me * 2);
        if (cama[me][1]) { p->x = cama[me][0]; p->y = p->peak = cama[me][1]; p->z = cama[me][2]; }
        return; }
    if (p->anda && p->ground && world_time % 18 == me * 4)
        {
        int pe = get((int)floorf(p->x), (int)floorf(p->y - .5f), (int)floorf(p->z));
        snd_bloco(15 + material(pe), pe);
    }
    if (0) { /* percorre os blocos de sistema */
        static const int sis[13] = {604, 605, 606, 607, 609, 611, 613, 615, 616, 617, 618, 619, 621};
        int k = 0;
        while (k < 13 && sis[k] != p->block) k++;
        p->block = sis[k >= 12 ? 0 : k + 1];
    }
    if (press & PAD_R1) p->hsel = (p->hsel + 1) % 9;
    if (press & PAD_L1) p->hsel = (p->hsel + 8) % 9;
    p->block = p->hot[p->hsel];
    
    
    if (!creative && (press & PAD_UP) && p->fruit > 0 && p->food < 20) {
        p->fruit--; snd(7); p->food = p->food > 16 ? 20 : p->food + 4;
    }
    float o[3] = {p->x, p->y + 1.6f, p->z}, d[3], t; int hit[3], prev[3], face, b;
    direction(p, 0, 0, d);
    b = cast(o, d, 5.0f, hit, prev, &face, &t);
    if (press & PAD_R2) {
        int i, best = -1; float near = b && t < 3.5f ? t : 3.5f;
        for (i = 0; i < NE; i++) {
            float e = ent[i].hp > 0 ? box(o, d, ent[i].x, ent[i].y, ent[i].z, ew[ent[i].type], eh[ent[i].type]) : -1;
            if (e >= 0 && e < near) { near = e; best = i; }
        }
        if (best >= 0) {
            Ent *e = &ent[best];
            static const int ordem[4] = {3, 1, 0, 2};
            int w = 3, n, critico = !p->ground && p->vy < -.02f && !p->voa;
            for (n = 0; n < 4; n++) if (p->tool[ordem[n]]) { w = ordem[n]; break; }
            p->mao = w;
            p->combo = p->combo % 3 + 1; p->janela = 45; /* 3 golpes seguidos */
            e->hp -= (2 + p->tool[w] * 2) * (critico ? 2 : 1) + (p->combo == 3 ? 3 : 0);
            if (p->combo == 3) {
                for (n = 0; n < 5; n++) solta(e->x + (n - 2) * .08f, e->y + .5f + n * .2f, e->z, 160 + n * 12, 8, 8);
                if (!solid(e->x + d[0], e->y, e->z + d[2])) { e->x += d[0]; e->z += d[2]; }
                snd(3);
            }
            if (critico) {
                e->cravada = 40; p->crit = 15; snd(3);
                for (n = 0; n < 4; n++) solta(e->x, e->y + eh[e->type], e->z, 170 + n * 10, 10, 10);
            } e->flash = 10; e->jorra = 60 + (critico ? 60 : 0) + (p->combo == 3 ? 40 : 0); snd(6); snd(21 + e->type); p->impacto = 10;
            solta(e->x, e->y + 1, e->z, 255, 230, 90);
            solta(e->x, e->y + .7f, e->z, 190, 20, 20);
            if (!solid(e->x + d[0] * .5f, e->y, e->z + d[2] * .5f)) { e->x += d[0] * .5f; e->z += d[2] * .5f; }
            if (p->tool[w] && --p->tdur[w] <= 0) p->tool[w] = 0;
            if (e->hp <= 0) { e->morre = 45; e->jorra = 110; solta(e->x, e->y + .5f, e->z, 255, 255, 255); solta(e->x, e->y + 1, e->z, 150, 10, 10); e->cool = 900; if (e->type == 9) { int q[3] = {AX, 9, AZ}; poe(q[0], q[1], q[2], 622); zerado = 1; snd(30); }
                if (e->type < 5) { p->fruit += 2; p->hide += 2; } }
            return;
        }
    }
    int in = b && hit[1] > 0 && hit[1] < H;
    int id = in ? (int)((unsigned)hit[0] * 73856093u ^ (unsigned)hit[1] * 19349663u ^ (unsigned)hit[2] * 83492791u) : -1;
    if (!(now & PAD_R2) || id != p->target) p->mine = 0;
    p->target = id;
    if (in && (now & PAD_R2)) {
        int k = b > 27 ? 0 : kind[b], lv = k >= 0 ? p->tool[k] : 0;
        if (k >= 0) p->mao = k;
        int min = k != 0 || b > 27 ? 0 : b == 24 ? 8 : b == 16 ? 7 : b == 26 || b == 27 ? 5 : b == 14 || b == 15 ? 4 : b == 25 ? 2 : 1;
        p->mine += 1 + lv * (k == 0 ? 2 : 1);
        if (creative ? (press & PAD_R2) != 0 : p->mine >= (b > 27 ? 40 : hard[b])) {
            p->mine = 0; snd_bloco(9 + material(b), b); solta(hit[0] + .5f, hit[1] + .5f, hit[2] + .5f, col[b][0], col[b][1], col[b][2]);
            if (poe(hit[0], hit[1], hit[2], 0) && !creative) {
                if (b == 617) esvaziar(p, achar_bau(hit));
                if (lv >= min) { int bb = b == 608 || b == 610 || b == 612 || b == 614 ? b - 1 : b; p->inv[bb]++; hotbar_add(p, bb); }
                energia();
                if (b == 6 && ++p->leaves % 3 == 0) p->fruit++;
                if (lv && --p->tdur[k] <= 0) { p->tool[k] = 0; snd(3); }
            }
        }
    }
    if (b && (press & PAD_L2) && !usar(p, b, hit)) {
        int x = prev[0], y = prev[1], z = prev[2];
        if (y > 0 && y < H && (!get(x, y, z) || get(x, y, z) == 620) && (creative || p->inv[p->block] > 0) && p->block > 0 && poe(x, y, z, p->block)) {
            snd_bloco(1, p->block);
            int bad = 0;
            for (i = 0; i < NP; i++) if (all[i].on && solid(all[i].x, all[i].y, all[i].z)) bad = 1;
            if (bad) poe(x, y, z, 0);
            else if (!creative) p->inv[p->block]--;
            energia();
        }
    }
}

