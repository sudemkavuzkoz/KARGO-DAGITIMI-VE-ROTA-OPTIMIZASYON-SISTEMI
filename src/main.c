#include "ortak.h"
#include "sistem.h"

#include <stdio.h>

int main(int argc, char *argv[]) {
    const char *rota_dosyasi = VARSAYILAN_ROTA_DOSYASI;
    const char *kargo_dosyasi = VARSAYILAN_KARGO_DOSYASI;
    KargoSistemi *sistem;

    konsol_utf8_ayarla();

    if (argc >= 3) {
        rota_dosyasi = argv[1];
        kargo_dosyasi = argv[2];
    }

    sistem = sistem_olustur(rota_dosyasi, kargo_dosyasi);
    if (sistem == NULL) {
        fprintf(stderr, "[KRITIK HATA] Sistem bellek yetersizligi nedeniyle baslatilamadi.\n");
        return 1;
    }

    sistem_calistir(sistem);
    sistem_yok_et(sistem);
    return 0;
}
