/* 27 blocos base + 512 decorativos (32 cores x 16 padroes) + ate 64 de mods */
static int col[NB + 1][3];
static char names[NB + 1][28];
static unsigned char pad_mod[64];
static void init_blocos(void) {
    static const int base[27][3] = {{80,170,60},{140,95,55},{125,125,135},{220,200,135},{110,75,40},{45,120,55},{170,70,55},
        {190,150,90},{150,140,130},{150,165,190},{240,245,250},{160,210,245},{55,55,60},{200,170,145},{235,195,50},{70,220,225},
        {75,70,85},{205,175,110},{230,225,215},{200,45,45},{45,75,200},{235,215,55},{175,100,170},{40,20,60},
        {205,115,70},{210,30,80},{30,190,100}};
    static const char *nb[27] = {"GRAMA","TERRA","PEDRA","AREIA","TRONCO","FOLHAS","TIJOLO","TABUA","CASCALHO","ARGILA","NEVE","GELO",
        "CARVAO","FERRO","OURO","DIAMANTE","BASALTO","ARENITO","MARMORE","LA VERMELHA","LA AZUL","LA AMARELA","COGUMELO","ROCHA NEGRA",
        "COBRE","RUBI","ESMERALDA"};
    static const char *cor[32] = {"BRANCO","PRATA","CINZA","PRETO","VERMELHO","VINHO","CORAL","LARANJA","AMBAR","AMARELO","LIMA","VERDE",
        "MUSGO","MENTA","TURQUESA","CIANO","CELESTE","AZUL","MARINHO","INDIGO","VIOLETA","ROXO","MAGENTA","ROSA","SALMAO","MARROM",
        "CAFE","BEGE","CREME","OLIVA","PETROLEO","LAVANDA"};
    static const unsigned rgb[32] = {0xEEEEEE,0xBBBBC4,0x808088,0x26262C,0xC8282C,0x80203C,0xF07060,0xF08020,0xF0B020,0xF0E040,0xA0E030,
        0x30A040,0x507030,0x90E8B8,0x30C0B0,0x20C8E8,0x90C8F8,0x3060D0,0x203070,0x483090,0x8048C0,0x602880,0xD030B0,0xF090C0,0xF8A088,
        0x80502C,0x503020,0xD8C098,0xF8ECC0,0x808028,0x206070,0xB8A0E8};
    static const char *pd[16] = {"LISO","TIJOLO","TABUA","PILAR","XADREZ","LISTRADO","PONTOS","MOLDURA","DIAGONAL","ONDA","MOSAICO",
        "GRADE","LADRILHO","CRUZ","ANEL","RUSTICO"};
    int i, c, p;
    for (i = 0; i < 27; i++) { memcpy(col[i + 1], base[i], sizeof col[0]); snprintf(names[i + 1], 28, "%s", nb[i]); }
    for (c = 0; c < 32; c++)
        for (p = 0; p < 16; p++) {
            i = 28 + c * 16 + p;
            col[i][0] = rgb[c] >> 16; col[i][1] = (rgb[c] >> 8) & 255; col[i][2] = rgb[c] & 255;
            snprintf(names[i], 28, "%s %s", pd[p], cor[c]);
        }
    nblocos = 539;
    FILE *f = fopen("cdrom0:\\MODS\\MODS.TXT;1", "r");
    char l[80], n[24], *q; int r, g, b;
    while (f && nblocos < 603 && fgets(l, sizeof l, f)) {
        if (l[0] == '#' || sscanf(l, "%23s %d %d %d %d", n, &r, &g, &b, &p) != 5) continue;
        for (q = n; *q; q++) if (*q == '_') *q = ' ';
        pad_mod[nblocos - 539] = p & 15;
        i = ++nblocos;
        col[i][0] = r & 255; col[i][1] = g & 255; col[i][2] = b & 255; snprintf(names[i], 28, "%s", n);
    }
    if (f) fclose(f);
    static const char *ns[19] = {"BANCADA","FORNO","TOCHA","LAMPADA","LAMPADA ACESA","CABO","CABO LIGADO","ALAVANCA","ALAVANCA LIGADA","PORTAO","PORTAO ABERTO","VIDRO","CAMA","BAU","MESA","CADEIRA","AGUA","PORTAL ESTELAR","PORTAL DE VOLTA"};
    static const int cs[19][3] = {{170,120,65},{95,95,100},{255,190,60},{110,90,60},{255,240,150},{60,90,110},{60,230,255},{130,110,90},{120,220,120},{140,90,50},{140,90,50},{190,230,240},{200,60,70},{160,100,40},{185,140,85},{145,105,65},{45,105,200},{150,40,220},{40,230,200}};
    for (i = 0; i < 19; i++) { memcpy(col[604 + i], cs[i], sizeof col[0]); snprintf(names[604 + i], 28, "%s", ns[i]); }
}
static int padrao(int b) { return b > 539 ? pad_mod[b - 540] : (b - 28) % 16; }
static int textura(int b, int u, int v) {
    int x = u & 15, y = v & 15, on;
    if (b == 620) return 90 + ((x + y + world_time / 8) & 7) * 3;
    if (b == 616) return y < 5 ? 140 : 90;
    if (b == 617) return (y == 6 || y == 7) ? 50 : (x > 6 && x < 9 && y > 7 && y < 11) ? 150 : 100;
    if (b >= 621) return ((x * x + y * y + world_time / 3) & 15) * 4 + 80;
    if (b >= 604) {
        if (b == 604) return (x % 5 == 0 || y % 5 == 0) ? 65 : 105;
        if (b == 605) return (x > 3 && x < 12 && y > 2 && y < 9) ? 35 : 100;
        if (b == 615) return (x == 0 || y == 0 || x == y) ? 120 : 95;
        return (x > 4 && x < 11 && y > 4 && y < 11) ? 125 : 85;
    }
    if (b <= 24) return atlas[b][y * 16 + x];
    if (b <= 27) return atlas[13][y * 16 + x];
    switch (padrao(b)) {
    case 1: on = y % 8 == 0 || (x + y / 8 * 8) % 16 == 0; break;
    case 2: on = y % 5 == 0; break;
    case 3: on = x % 5 == 0; break;
    case 4: on = ((x / 4) ^ (y / 4)) & 1; break;
    case 5: on = (y / 3) & 1; break;
    case 6: on = x % 4 == 1 && y % 4 == 1; break;
    case 7: on = x < 2 || x > 13 || y < 2 || y > 13; break;
    case 8: on = ((x + y) / 3) & 1; break;
    case 9: on = ((y + ((x / 4) & 1) * 2) / 3) & 1; break;
    case 10: on = ((x * 7) ^ (y * 13)) & 4; break;
    case 11: on = x % 4 == 0 || y % 4 == 0; break;
    case 12: on = x % 8 == 0 || y % 8 == 0; break;
    case 13: on = (x > 5 && x < 10) || (y > 5 && y < 10); break;
    case 14: on = ((x - 8) * (x - 8) + (y - 8) * (y - 8)) / 12 == 2; break;
    case 15: on = ((x * 73) ^ (y * 151)) & 8; break;
    default: on = 0;
    }
    return on ? 70 : 100 + ((x * 3 ^ y * 5) & 7);
}

