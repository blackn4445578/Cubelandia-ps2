static int save_game(const Player *p) {
    char path[48]; int w;
    mkdir("mc0:CUBELANDIA", 0777);
    snprintf(path, sizeof path, "mc0:CUBELANDIA/MUNDO%d.BIN", slot_world);
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    w = fwrite("CUBE", 4, 1, f) == 1 && fwrite(&creative, 4, 1, f) == 1 && fwrite(&seed, 4, 1, f) == 1
        && fwrite(&nedit, 4, 1, f) == 1 && fwrite(edits, sizeof(Edicao), nedit, f) == (size_t)nedit && fwrite(&zerado, 4, 1, f) == 1 && fwrite(cama, sizeof cama, 1, f) == 1
        && fwrite(&nbau, 4, 1, f) == 1 && fwrite(baus, sizeof baus, 1, f) == 1 && fwrite(p, sizeof(Player), NP, f) == NP;
    return fclose(f) == 0 && w;
}

static int load_game(Player *p) {
    char path[48], id[4]; int ok;
    snprintf(path, sizeof path, "mc0:CUBELANDIA/MUNDO%d.BIN", slot_world);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    ok = fread(id, 4, 1, f) == 1 && !memcmp(id, "CUBE", 4) && fread(&creative, 4, 1, f) == 1 && fread(&seed, 4, 1, f) == 1
         && fread(&nedit, 4, 1, f) == 1 && nedit >= 0 && nedit <= MAXED && fread(edits, sizeof(Edicao), nedit, f) == (size_t)nedit && fread(&zerado, 4, 1, f) == 1 && fread(cama, sizeof cama, 1, f) == 1
         && fread(&nbau, 4, 1, f) == 1 && fread(baus, sizeof baus, 1, f) == 1 && fread(p, sizeof(Player), NP, f) == NP;
    fclose(f);
    if (!ok) nedit = 0;
    limpa_cache();
    return ok;
}

