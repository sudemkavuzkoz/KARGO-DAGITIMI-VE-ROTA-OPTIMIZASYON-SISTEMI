#include "ortak.h"
#include "sistem.h"

#include <stdio.h>

int main(int argc, char *argv[]) {
    const char *rota_dosyasi = NULL;
    const char *kargo_dosyasi = NULL;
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
#ifdef BELLEK_DENETIM
    if (!bellek_rapor_yazdir()) {
        fprintf(stderr, "[KRITIK] Program cikisinda bellek sizintisi tespit edildi!\n");
        return 1;
    }
#endif
    return 0;
}
