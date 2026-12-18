/* Cubelandia: base voxel original para PS2 (1-2 jogadores) */
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <libmtap.h>
#include <audsrv.h>
#include <malloc.h>
#include <sbv_patches.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define H 24
#define NB 622
static int nblocos = 539;
#define NE 14
#define NP 4
#define NR 14
#define AX 20008
#define AZ 8
static int slot_world = 1;
static int pp[NP][2] = {{0,0},{1,0},{-1,0},{-1,0}}; /* porta, slot */
static int seed = 1, creative = 0, cel = 14, autoq = 1, sombras = 1; /* tamanho do pixel: 8 alta, 10 media, 16 baixa */
typedef struct { int x, y, z, b, n; } Bau;
static Bau baus[64]; static int nbau = 0, zerado = 0; static float cama[4][3];
/* controles: pular, agachar, atacar, usar, item anterior, proximo, inventario, criar */
static const int padrao_bt[8] = {PAD_CROSS, PAD_CIRCLE, PAD_R2, PAD_L2, PAD_L1, PAD_R1, PAD_TRIANGLE, PAD_SQUARE};
static int mapa[8] = {PAD_CROSS, PAD_CIRCLE, PAD_R2, PAD_L2, PAD_L1, PAD_R1, PAD_TRIANGLE, PAD_SQUARE};
static unsigned remapear(unsigned raw) {
    unsigned out = raw; int i;
    for (i = 0; i < 8; i++) out &= ~padrao_bt[i];
    for (i = 0; i < 8; i++) if (raw & mapa[i]) out |= padrao_bt[i];
    return out;
}
static char padbuf[NP][256] __attribute__((aligned(64)));

typedef struct { float x, y, z, yaw, pitch, vy; int block, ground, on; unsigned old; int inv[NB + 1]; int hp, food, tick, sticks, fruit, pick, dur, mine, target, leaves, craft, sel; float peak; int tool[4], tdur[4], arm[4], adur[4], hide, swing, hurtfx, anda, impacto, cam, voa, toque, venceu, crit, mao, combo, janela, cur, hot[9], hsel, alvo, nada, corre, naagua; } Player;
typedef struct { float x, y, z, vx, vz; int type, hp, cool, flash, morre, cravada, jorra; } Ent;
typedef struct { float x, y, z, vx, vy, vz; int vida, r, g, b; } Part;
static Part part[360]; static int prox = 0;
static void bolha(float x, float y, float z) {
    Part q = {x, y, z, 0, .06f, 0, 40, 190, 225, 255};
    part[prox] = q; prox = (prox + 1) % 360;
}
static void jorro(float x, float y, float z, int s) { /* esguicho de sangue */
    int i;
    for (i = 0; i < 5; i++, prox = (prox + 1) % 360) {
        Part q = {x, y, z, ((s + i * 7) % 7 - 3) * .014f, .1f + ((s * 3 + i) % 4) * .025f, ((s * 5 + i * 3) % 7 - 3) * .014f, 70, 190, 8, 8};
        part[prox] = q;
    }
}
static void solta(float x, float y, float z, int r, int g, int b) {
    int i;
    for (i = 0; i < 24; i++, prox = (prox + 1) % 360) {
        Part q = {x, y, z, (i % 5 - 2) * .025f, .04f + (i % 3) * .025f, (i * 3 % 5 - 2) * .025f, r > 100 && g < 40 ? 200 : 25, r, g, b}; /* sangue fica no chao */
        part[prox] = q;
    }
}
static Ent ent[NE];
static int world_time = 0;
static int night(void) { return world_time % 14400 > 8400; }

static int get(int x, int y, int z);

