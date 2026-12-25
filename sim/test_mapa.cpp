// test_mapa: porownuje rtl/mapa.sv z oryginalnymi PROM-ami (wszystkie adresy i tryby)
#include "Vmapa_pamieci.h"
#include <cstdio>
int main(int, char **v) {
    unsigned char mem[512], io[512]; FILE *f = fopen(v[1], "rb"); if (!f || fread(mem, 1, 512, f) != 512) return 2; fclose(f);
    f = fopen(v[2], "rb"); if (!f || fread(io, 1, 512, f) != 512) return 2; fclose(f);
    Vmapa_pamieci m; int zle = 0;
    for (int tr = 0; tr < 8; tr++) for (int k = 0; k < 64; k++) {
        m.a = k << 10; m.boot = tr & 1; m.f7q1 = tr >> 1 & 1; m.relok = tr >> 2 & 1; m.eval(); int c = mem[tr << 6 | k];
        if (m.rom_bas0 != !(c & 1) || m.rom_bas1 != !(c & 2) || m.rom_boot != !(c & 16) || m.ram != !(c & 8)) { zle++; printf("pamiec tryb %d adres %04X prom %02X\n", tr, k << 10, c); }
    }
    for (int a = 0; a < 256; a++) {
        int c = io[a]; bool w[6] = {a == 0xFE || a == 0xFB || a == 0x7F, a == 0xF7, a == 0x1F || (a & 0xFC) == 0xDC, (a & 0xFE) == 0xEE, (a & 0xFE) == 0xBE, a == 0xF1};
        for (int b = 0; b < 6; b++) if (w[b] != !(c >> b & 1)) { zle++; printf("port %02X bit %d\n", a, b); }
    }
    printf("mapa: %d bledow\n", zle); return zle != 0;
}
