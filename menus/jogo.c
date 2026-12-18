static int pad_now(int i, struct padButtonStatus *s) {
    if (pp[i][0] < 0 || padGetState(pp[i][0], pp[i][1]) != PAD_STATE_STABLE || !padRead(pp[i][0], pp[i][1], s)) return 0;
    return 0xffff ^ s->btns;
}

static int conectado(int i) { return pp[i][0] >= 0 && padGetState(pp[i][0], pp[i][1]) == PAD_STATE_STABLE; }
/* segurar X por 5 segundos (conta ciclos do processador): retorna 0 a 100 */
static int segura_x(int i) {
    static unsigned ini[NP]; static int ativo[NP]; struct padButtonStatus s; unsigned t, d;
    if (!(pad_now(i, &s) & PAD_CROSS)) { ativo[i] = 0; return 0; }
    __asm__ volatile("mfc0 %0, $9" : "=r"(t));
    if (!ativo[i]) { ativo[i] = 1; ini[i] = t; }
    d = t - ini[i];
    return d >= 1474560000u ? 100 : (int)(d / 14745600u);
}

/* mostra a etapa do carregamento (ajuda a achar onde trava) */
static void boot(GSGLOBAL *gs, const char *t) {
    int i;
    for (i = 0; i < 2; i++) {
        gsKit_clear(gs, GS_SETREG_RGBAQ(20, 20, 35, 0x80, 0));
        text(gs, 150, 170, 8, "CUBELANDIA", 1);
        text(gs, 200, 260, 4, t, 0);
        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
    }
}

int main(void) {
    static Player p[NP]; int i, mode[NP] = {0};
    SifInitRpc(0);
    SifLoadModule("rom0:XSIO2MAN", 0, NULL);
    SifLoadModule("rom0:XMTAPMAN", 0, NULL);
    SifLoadModule("rom0:XPADMAN", 0, NULL);
    SifLoadModule("rom0:XMCMAN", 0, NULL);
    SifLoadModule("rom0:XMCSERV", 0, NULL);
    mtapInit();
    padInit(0);
    /* multitap na porta 1: jogadores 1-4 nele; na porta 2: jogadores 3 e 4 */
    if (mtapPortOpen(0) == 1) for (i = 0; i < NP; i++) { pp[i][0] = 0; pp[i][1] = i; }
    else if (mtapPortOpen(1) == 1) for (i = 2; i < NP; i++) { pp[i][0] = 1; pp[i][1] = i - 1; }
    for (i = 0; i < NP; i++) if (pp[i][0] >= 0) padPortOpen(pp[i][0], pp[i][1], padbuf[i]);
    GSGLOBAL *gs = gsKit_init_global();
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC, D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(gs);
    gsKit_mode_switch(gs, GS_ONESHOT);
    boot(gs, "AUDIO"); audio_inicia();
    boot(gs, "BLOCOS"); init_blocos();
    boot(gs, "IMAGEM"); imagem_inicia(gs);
    boot(gs, "MENU");
    FILE *cfg = fopen("mc0:CUBELANDIA/CONFIG.BIN", "rb");
    if (cfg) { int tmp[8]; if (fread(tmp, sizeof tmp, 1, cfg) == 1) memcpy(mapa, tmp, sizeof mapa); fclose(cfg); }
    enum { MENU, PLAY, PAUSE, CONF, LOBBY, INFO } screen = MENU;
    int sel = 0, msg = 0, choice = 0; unsigned frames = 0;
    int info = 0, ready[NP] = {1}, prog_join[NP] = {0}, tmenu = 0, ant = -1; unsigned old = 0xffff; const char *note = "";
    while (1) {
        struct padButtonStatus s; unsigned now, press;
        for (i = 0; i < NP; i++)
            if (!mode[i] && pp[i][0] >= 0 && padGetState(pp[i][0], pp[i][1]) == PAD_STATE_STABLE) {
                padSetMainMode(pp[i][0], pp[i][1], PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);
                mode[i] = 1;
            }
        frames++;
        { /* qualidade automatica: ajusta o tamanho do pixel pelo tempo de cada imagem */
            static unsigned tp = 0, tn; static unsigned long long soma = 0; static int nf = 0;
            static const int nivel[4] = {10, 14, 20, 28};
            __asm__ volatile("mfc0 %0, $9" : "=r"(tn));
            if (tp && screen == PLAY && autoq) {
                soma += (tn - tp) / 1000;
                if (++nf == 30) {
                    unsigned media = (unsigned)(soma / 30); int k = 0;
                    while (k < 3 && nivel[k] != cel) k++;
                    if (media > 12000 && k < 3) cel = nivel[k + 1]; else if (media < 5600 && k > 0) cel = nivel[k - 1];
                    soma = 0; nf = 0;
                }
            }
            tp = tn;
        }
        if ((int)screen != ant) { tmenu = 0; ant = screen; }
        tmenu++;
        now = pad_now(0, &s); press = now & ~old; old = now;
        if (screen != PLAY && press) snd((press & PAD_CROSS) ? 30 : 4);
        int items = screen == MENU ? 11 : screen == CONF ? 8 : 3;
        if (press & PAD_UP) sel = (sel + items - 1) % items;
        if (press & PAD_DOWN) sel = (sel + 1) % items;
        gsKit_clear(gs, GS_SETREG_RGBAQ(30, 60, 90, 0x80, 0));
        if (screen == CONF) {
            static const char *acao[8] = {"PULAR", "AGACHAR", "ATACAR", "USAR", "ITEM ANTERIOR", "PROXIMO ITEM", "INVENTARIO", "CRIAR"};
            static const char *nome[8] = {"X", "BOLINHA", "R2", "L2", "L1", "R1", "TRIANGULO", "QUADRADO"};
            int step = (press & PAD_RIGHT) ? 1 : (press & PAD_LEFT) ? 7 : 0, k;
            if (step) { /* troca com quem usava o botao */
                for (k = 0; padrao_bt[k] != mapa[sel]; k++);
                int novo = padrao_bt[(k + step) % 8];
                for (i = 0; i < 8; i++) if (mapa[i] == novo) mapa[i] = mapa[sel];
                mapa[sel] = novo;
            }
            text(gs, 100, 40, 5, "CONTROLES   START VOLTA", 0);
            for (i = 0; i < 8; i++) {
                char a[40];
                for (k = 0; padrao_bt[k] != mapa[i]; k++);
                snprintf(a, sizeof a, "%s  %s", acao[i], nome[k]);
                text(gs, 100, 90 + i * 36, 4, a, i == sel);
            }
            if (press & PAD_START) {
                mkdir("mc0:CUBELANDIA", 0777);
                FILE *c = fopen("mc0:CUBELANDIA/CONFIG.BIN", "wb");
                if (c) { fwrite(mapa, sizeof mapa, 1, c); fclose(c); }
                screen = MENU; sel = 0;
            }
        } else if (screen == INFO) {
            gsKit_prim_sprite(gs, 20, 14, 620, 432, 3, GS_SETREG_RGBAQ(25,25,40,0x80,0));
            if (info == 0) {
                static const char *l[12] = {"ANALOGICO ESQUERDO ANDA   DIREITO OLHA", "L3 CORRE   X PULA   BOLINHA AGACHA", "R2 ATACA E MINERA   L2 COLOCA E USA", "L1 E R1 TROCAM O SLOT DA BARRA",
                    "TRIANGULO INVENTARIO   QUADRADO CRIAR", "CIMA COME   R3 OU BAIXO MUDA A CAMERA", "NO CRIATIVO DOIS TOQUES EM X VOAM", "CAMA PULA A NOITE E MARCA O RENASCIMENTO",
                    "BAU GUARDA ITENS   FORNO FUNDE", "ALAVANCA LIGA CABOS E LAMPADAS", "TRES DIAMANTES FAZEM O PORTAL ESTELAR", "VENCA O CHEFE E ZERE O MUNDO"};
                text(gs, 40, 26, 5, "AJUDA", 1);
                for (i = 0; i < 12; i++) text(gs, 40, 80 + i * 28, 2, l[i], 0);
            } else {
                text(gs, 40, 26, 5, "CREDITOS", 1);
                text(gs, 40, 100, 3, "CUBELANDIA", 1);
                text(gs, 40, 140, 2, "JOGO ORIGINAL PARA PLAYSTATION 2", 0);
                text(gs, 40, 170, 2, "CODIGO ARTE MODELOS MUSICAS E SONS", 0);
                text(gs, 40, 190, 2, "CRIADOS DO ZERO PARA ESTE JOGO", 0);
                text(gs, 40, 240, 2, "OBRIGADO POR JOGAR", 1);
            }
            text(gs, 40, 400, 2, "BOLINHA VOLTA", 0);
            if (press & (PAD_CIRCLE | PAD_CROSS | PAD_START)) { screen = MENU; sel = 9 + info; }
        } else if (screen == LOBBY) {
            imagem_fundo(gs);
            text(gs, 150, 20 + (int)(sinf(frames * .08f) * 3), 6, "MULTIPLAYER", 1);
            text(gs, 100, 78, 3, "SEGURE X POR 5 SEGUNDOS PARA ENTRAR", 0);
            for (i = 0; i < NP; i++) {
                float x = 12 + i * 156, y = 130, bob = 0;
                int con = conectado(i), prog = 0;
                if (i == 0) ready[0] = 1;
                else if (!con) ready[i] = 0;
                else if (!ready[i]) { prog = segura_x(i); if (prog >= 100) { ready[i] = 1; snd(30); } }
                if (ready[i]) bob = sinf(frames * .12f + i) * 4;
                gsKit_prim_sprite(gs, x - 2, y - 2, x + 142, y + 222, 3, ready[i] ? GS_SETREG_RGBAQ(255,220,60,0x80,0) : GS_SETREG_RGBAQ(10,10,15,0x80,0));
                gsKit_prim_sprite(gs, x, y, x + 140, y + 220, 4, GS_SETREG_RGBAQ(45,45,60,0x80,0));
                char t[24]; snprintf(t, sizeof t, "JOGADOR %d", i + 1);
                text(gs, x + 10, y + 10, 2, t, 0);
                text(gs, x + 10, y + 192, 2, ready[i] ? "PRONTO" : con ? "SEGURE X" : "SEM CONTROLE", ready[i]);
                if (con) { /* boneco do jogador, mexendo quando pronto */
                    gsKit_prim_sprite(gs, x + 55, y + 50 + bob, x + 85, y + 80 + bob, 5, GS_SETREG_RGBAQ(skin[i][0][0], skin[i][0][1], skin[i][0][2], 0x80, 0));
                    gsKit_prim_sprite(gs, x + 48, y + 80 + bob, x + 92, y + 130 + bob, 5, GS_SETREG_RGBAQ(skin[i][1][0], skin[i][1][1], skin[i][1][2], 0x80, 0));
                    gsKit_prim_sprite(gs, x + 50, y + 130 + bob, x + 68, y + 175, 5, GS_SETREG_RGBAQ(skin[i][2][0], skin[i][2][1], skin[i][2][2], 0x80, 0));
                    gsKit_prim_sprite(gs, x + 72, y + 130 + bob, x + 90, y + 175, 5, GS_SETREG_RGBAQ(skin[i][2][0], skin[i][2][1], skin[i][2][2], 0x80, 0));
                }
                if (prog > 0 && !ready[i]) gsKit_prim_sprite(gs, x + 10, y + 176, x + 10 + prog * 1.2f, y + 186, 6, GS_SETREG_RGBAQ(255,220,60,0x80,0));
            }
            text(gs, 40, 368, 2, "START NOVO MUNDO   SELECT MUNDO SALVO", 0);
            text(gs, 40, 388, 2, "BOLINHA VOLTA", 0);
            if (press & PAD_CIRCLE) { screen = MENU; sel = 8; }
            if (press & (PAD_START | PAD_SELECT)) {
                int ok = 1;
                if (press & PAD_START) {
                    unsigned t; __asm__ volatile("mfc0 %0, $9" : "=r"(t));
                    seed = choice ? choice : (int)(((t ^ (frames * 2654435761u)) >> 4) % 999999u) + 1;
                    generate(); for (i = 0; i < NP; i++) spawn(&p[i], 20.5f + i * 2);
                } else ok = load_game(p);
                if (ok) {
                    for (i = 0; i < NP; i++) { p[i].old = 0xffff; p[i].on = ready[i]; }
                    reset_ents(); world_time = 0; msg = 0; screen = PLAY;
                } else { screen = MENU; note = "SEM MUNDO SALVO"; msg = 120; }
            }
        } else if (screen == MENU) {
            { /* fundo: o proprio mundo girando devagar */
                static Player vit[NP]; static int pronto = 0;
                if (!pronto) { generate(); spawn(&vit[0], 24.5f); vit[0].pitch = -.12f; vit[0].on = 1; pronto = 1; }
                vit[0].yaw += .004f; world_time++;
                if (capa_ok) imagem_fundo(gs); else render(gs, vit, 0, 0, 0, 640 / cel, 448 / cel);
            }
            if ((press & PAD_CROSS) && sel == 5) { screen = CONF; sel = 0; press = 0; }
            if ((press & PAD_CROSS) && sel == 8) { screen = LOBBY; press = 0; }
            if ((press & PAD_CROSS) && (sel == 9 || sel == 10)) { screen = INFO; info = sel - 9; press = 0; }
            int step = (press & PAD_RIGHT) ? 1 : (press & PAD_LEFT) ? -1 : 0;
            if (sel == 0 && step) slot_world = (slot_world + step + 7) % 8 + 1;
            if (sel == 3 && step) choice = (choice + step + 1000) % 1000; /* 0 = aleatoria */
            if (sel == 4 && step) creative = !creative;
            if (sel == 7 && step) sombras = !sombras;
            if (sel == 6 && step) { if (autoq) { autoq = 0; cel = 10; } else if (cel == 10) cel = 14; else if (cel == 14) cel = 20; else autoq = 1; }
            if ((press & PAD_CROSS) && (sel == 1 || sel == 2)) {
                int ok = sel == 1 ? load_game(p) : 0;
                if (sel == 2) {
                    unsigned t; __asm__ volatile("mfc0 %0, $9" : "=r"(t)); /* contador do processador */
                    seed = choice ? choice : (int)(((t ^ (frames * 2654435761u)) >> 4) % 999999u) + 1;
                    generate(); for (i = 0; i < NP; i++) spawn(&p[i], 20.5f + i * 2); ok = 1; }
                if (ok) {
                    for (i = 0; i < NP; i++) { p[i].old = 0xffff; p[i].on = i == 0; }
                    reset_ents(); world_time = 0; msg = 0; screen = PLAY;
                } else { note = "SEM MUNDO SALVO"; msg = 120; }
            }
            char w[16], a[32], b[32];
            char q[24];
            snprintf(q, sizeof q, "QUALIDADE %s", autoq ? "AUTO" : cel == 10 ? "ALTA" : cel == 14 ? "MEDIA" : "BAIXA");
            snprintf(w, sizeof w, "MUNDO %d", slot_world);
            if (choice) snprintf(a, sizeof a, "SEMENTE %d", choice);
            else snprintf(a, sizeof a, "SEMENTE ALEATORIA");
            snprintf(b, sizeof b, "MODO %s", creative ? "CRIATIVO" : "SOBREVIVENCIA");
            char sh[24];
            snprintf(sh, sizeof sh, "SHADERS %s", sombras ? "LIGADO" : "DESLIGADO");
            const char *m[11] = {w, "CONTINUAR", "NOVO MUNDO", a, b, "CONTROLES", q, sh, "JOGAR MULTIPLAYER", "AJUDA", "CREDITOS"};
            gsKit_prim_sprite(gs, 60, 18, 580, 92, 3, GS_SETREG_RGBAQ(20,20,35,0x80,0));
            text(gs, 128, 30 + (int)(sinf(frames * .08f) * 4), 9, "CUBELANDIA", 1);
            for (i = 0; i < 11; i++) { /* botoes entram deslizando e o selecionado pulsa */
                float y = 96 + i * 30, pul = i == sel ? 2 + sinf(frames * .2f) * 2 : 0;
                float dx = tmenu < 24 + i * 2 ? (24 + i * 2 - tmenu) * 14.0f * (i % 2 ? 1 : -1) : 0;
                gsKit_prim_sprite(gs, 170 + dx - pul, y - 2 - pul, 470 + dx + pul, y + 28 + pul, 3, i == sel ? GS_SETREG_RGBAQ(255,255,255,0x80,0) : GS_SETREG_RGBAQ(10,10,15,0x80,0));
                gsKit_prim_sprite(gs, 172 + dx - pul, y - pul, 468 + dx + pul, y + 26 + pul, 4, i == sel ? GS_SETREG_RGBAQ(95,105,150,0x80,0) : GS_SETREG_RGBAQ(70,70,85,0x80,0));
                text(gs, 320 + dx - 6 * (int)strlen(m[i]), y + 6, 3, m[i], i == sel);
            }
        } else {
            if (screen == PLAY) {
                if (press & PAD_START) { screen = PAUSE; sel = 0; }
                else {
                    for (i = 0; i < NP; i++) {
                                if (i && !p[i].on) { /* entra segurando X por 5 segundos */
                            prog_join[i] = conectado(i) ? segura_x(i) : 0;
                            if (prog_join[i] >= 100) {
                                spawn(&p[i], p[0].x); p[i].x = p[0].x + 1; p[i].z = p[0].z; p[i].y = p[i].peak = p[0].y;
                                p[i].on = 1; prog_join[i] = 0; snd(30);
                            }
                        }
                        if (p[i].on) update(p, i);
                    }
                    ai(p);
                    if (world_time && world_time % 21600 == 0) { note = save_game(p) ? "SALVO AUTOMATICO" : "ERRO AO SALVAR"; msg = 120; }
                }
            } else if (press & (PAD_CROSS | PAD_START)) {
                if ((press & PAD_START) || sel == 0) screen = PLAY;
                else if (sel == 1) { note = save_game(p) ? "SALVO" : "ERRO AO SALVAR"; msg = 120; }
                else { screen = MENU; sel = 0; msg = 0; }
                for (i = 0; i < NP; i++) p[i].old = 0xffff;
            }
            int n = 0, k = 0;
            for (i = 0; i < NP; i++) n += p[i].on != 0;
            for (i = 0; i < NP; i++) {
                if (!p[i].on) continue;
                int left = 0, top = 0, w = 640, h = 448;
                if (n == 2) { h = 224; top = k * 224; }
                else if (n == 3) { h = 224; if (k) { w = 320; left = (k - 1) * 320; top = 224; } }
                else if (n == 4) { w = 320; h = 224; left = (k % 2) * 320; top = (k / 2) * 224; }
                render(gs, p, i, left, top, w / cel, h / cel);
                hud(gs, &p[i], left, top, w, h);
                k++;
            }
            for (i = 1; i < NP; i++) /* aviso de entrada de novos controles */
                if (!p[i].on && conectado(i)) {
                    char t[24]; float x = 20 + (i - 1) * 200;
                    snprintf(t, sizeof t, "J%d SEGURE X", i + 1);
                    text(gs, x, 414, 2, t, 0);
                    gsKit_prim_sprite(gs, x, 432, x + 160, 440, 6, GS_SETREG_RGBAQ(15,15,20,0x80,0));
                    gsKit_prim_sprite(gs, x, 432, x + prog_join[i] * 1.6f, 440, 7, GS_SETREG_RGBAQ(255,220,60,0x80,0));
                }
            if (screen == PAUSE) {
                const char *m[3] = {"VOLTAR", "SALVAR", "MENU"};
                gsKit_prim_sprite(gs, 180, 120, 460, 300, 5, GS_SETREG_RGBAQ(20,20,30,0x80,0));
                for (i = 0; i < 3; i++) {
                    float y = 140 + i * 50;
                    if (i == sel) gsKit_prim_sprite(gs, 200, y, 215, y + 30, 6, GS_SETREG_RGBAQ(255,220,60,0x80,0));
                    text(gs, 230, y, 6, m[i], i == sel);
                }
            }
        }
        if (screen == PAUSE) { char t[24]; snprintf(t, sizeof t, "SEMENTE %d", seed); text(gs, 230, 320, 4, t, 0); }
        if (msg > 0) { msg--; text(gs, 150, 432, 3, note, 1); }
        trilha = screen == MENU || screen == LOBBY || screen == CONF || screen == INFO ? 0 : p[0].x > 19000 ? 15 : night() ? 8 + bioma((int)p[0].x, (int)p[0].z) : 1 + bioma((int)p[0].x, (int)p[0].z);
        audio_atualiza();
        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
    }
    return 0;
}
