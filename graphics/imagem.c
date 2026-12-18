/* imagem de fundo: IMAGENS/CAPA.RAW (320x240, 16 bits) vira uma grade de cores suaves, sem textura da GS */
#define IGX 40
#define IGY 30
static unsigned grade[IGY + 1][IGX + 1];
static int capa_ok = 0;
static void imagem_inicia(GSGLOBAL *gs) {
    int x, y;
    (void)gs;
    FILE *f = fopen("cdrom0:\\IMAGENS\\CAPA.RAW;1", "rb");
    if (!f) return;
    unsigned short *px = malloc(320 * 240 * 2);
    if (!px || fread(px, 2, 320 * 240, f) != 320 * 240) { fclose(f); free(px); return; }
    fclose(f);
    for (y = 0; y <= IGY; y++)
        for (x = 0; x <= IGX; x++) {
            int sx = x * 319 / IGX, sy = y * 239 / IGY;
            unsigned short v = px[sy * 320 + sx];
            grade[y][x] = ((v & 31) << 3) << 16 | (((v >> 5) & 31) << 3) << 8 | (((v >> 10) & 31) << 3);
        }
    free(px);
    capa_ok = 1;
}
static void imagem_fundo(GSGLOBAL *gs) {
    int x, y, n;
    if (!capa_ok) return;
    for (y = 0; y < IGY; y++)
        for (x = 0; x < IGX; x++) {
            u64 c[4]; float x0 = x * 640.0f / IGX, x1 = (x + 1) * 640.0f / IGX, y0 = y * 448.0f / IGY, y1 = (y + 1) * 448.0f / IGY;
            for (n = 0; n < 4; n++) {
                unsigned v = grade[y + n / 2][x + n % 2];
                c[n] = GS_SETREG_RGBAQ(v >> 16, (v >> 8) & 255, v & 255, 0x80, 0);
            }
            gsKit_prim_quad_gouraud(gs, x0, y0, x1, y0, x0, y1, x1, y1, 1, c[0], c[1], c[2], c[3]);
        }
}

