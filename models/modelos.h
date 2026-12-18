/* caixas: minimo, maximo, parte (0 cabeca, 1 tronco/braco, 2 perna) */
typedef struct { float lo[3], hi[3]; int parte; } Caixa;
static const Caixa quadrupede[] = {
 {{-.3f,.35f,-.45f},{.3f,.75f,.3f},1}, {{-.22f,.55f,.3f},{.22f,.95f,.65f},0},
 {{-.28f,0,-.42f},{-.12f,.35f,-.26f},2}, {{.12f,0,-.42f},{.28f,.35f,-.26f},2},
 {{-.28f,0,.12f},{-.12f,.35f,.28f},2}, {{.12f,0,.12f},{.28f,.35f,.28f},2}};
static const Caixa bipede[] = {
 {{-.25f,1.3f,-.25f},{.25f,1.8f,.25f},0}, {{-.25f,.7f,-.13f},{.25f,1.3f,.13f},1},
 {{-.4f,.7f,-.1f},{-.25f,1.3f,.1f},1}, {{.25f,.7f,-.1f},{.4f,1.3f,.1f},1},
 {{-.23f,0,-.11f},{-.03f,.7f,.11f},2}, {{.03f,0,-.11f},{.23f,.7f,.11f},2}};
