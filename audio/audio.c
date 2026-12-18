/* musica em fluxo do disco + 4 vozes de efeitos */
extern unsigned char audsrv_irx[]; extern unsigned int size_audsrv_irx;
#define NS 33
static short efeito[NS][7000]; static int tam[NS], voz[4] = {-1,-1,-1,-1}, prox_voz = 0;
static float pos[4], passo_voz[4];
static int trilha = 0, aberta = -1, tem_audio = 0;
static FILE *musica;
static void snd(int n) { voz[prox_voz] = n; pos[prox_voz] = 0; passo_voz[prox_voz] = 1; prox_voz = (prox_voz + 1) % 4; }
/* cada bloco toca o som do material num tom proprio */
static void snd_bloco(int n, int b) { int v = prox_voz; snd(n); passo_voz[v] = .65f + b * .0013f; }
/* 0 pedra, 1 terra, 2 madeira, 3 folhas, 4 areia, 5 neve/gelo */
static int material(int b) {
    if (b > 27) return (b - 28) % 16 % 6;
    if (b == 1 || b == 2 || b == 10) return 1;
    if (b == 5 || b == 8) return 2;
    if (b == 6 || b == 23 || (b >= 20 && b <= 22)) return 3;
    if (b == 4 || b == 9) return 4;
    if (b == 11 || b == 12) return 5;
    return 0;
}
static void abre_musica(void) {
    char c[32];
    if (musica) fclose(musica);
    snprintf(c, sizeof c, "cdrom0:\\MUSICA\\MUS%d.RAW;1", trilha + 1);
    musica = fopen(c, "rb"); aberta = trilha;
}
static void audio_inicia(void) {
    int i, r; char c[32]; struct audsrv_fmt_t f;
    sbv_patch_enable_lmb();
    SifLoadModule("rom0:LIBSD", 0, NULL);
    SifExecModuleBuffer(audsrv_irx, size_audsrv_irx, 0, NULL, &r);
    if (audsrv_init() != 0) return;
    f.bits = 16; f.freq = 22050; f.channels = 1;
    audsrv_set_format(&f); audsrv_set_volume(MAX_VOLUME);
    for (i = 0; i < NS; i++) {
        snprintf(c, sizeof c, "cdrom0:\\SONS\\SOM%d.RAW;1", i);
        FILE *a = fopen(c, "rb");
        if (a) { tam[i] = fread(efeito[i], 2, 7000, a); fclose(a); }
    }
    abre_musica(); tem_audio = 1;
}
static void audio_atualiza(void) {
    static short b[1024]; int i, k, n, v;
    if (tem_audio && trilha != aberta) abre_musica();
    for (v = 0; tem_audio && v < 4 && audsrv_available() >= (int)sizeof b; v++) {
        n = musica ? (int)fread(b, 2, 1024, musica) : 0;
        if (n < 1024) { memset(b + n, 0, (1024 - n) * 2); abre_musica(); }
        for (i = 0; i < 1024; i++) {
            int m = b[i];
            for (k = 0; k < 4; k++)
                if (voz[k] >= 0) {
                    if (pos[k] >= tam[voz[k]]) voz[k] = -1;
                    else { m += efeito[voz[k]][(int)pos[k]]; pos[k] += passo_voz[k]; }
                }
            b[i] = m > 32000 ? 32000 : m < -32000 ? -32000 : m;
        }
        audsrv_play_audio((char *)b, sizeof b);
    }
}
