#include "islem_yigiti.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

IslemYigiti *yigit_olustur(size_t azami_boyut) {
    IslemYigiti *y = (IslemYigiti *)malloc(sizeof(IslemYigiti));
    if (y == NULL) {
        return NULL;
    }
    y->kapasite = 16;
    y->boyut = 0;
    y->azami_boyut = azami_boyut > 0 ? azami_boyut : 64;
    y->dizi = (IslemKaydi *)malloc(y->kapasite * sizeof(IslemKaydi));
    if (y->dizi == NULL) {
        free(y);
        return NULL;
    }
    return y;
}

const char *islem_tipi_metin(IslemTipi tip) {
    switch (tip) {
        case ISLEM_EKLE: return "Kargo Eklendi";
        case ISLEM_SIL: return "Kargo Silindi";
        case ISLEM_DAGITIMA_CIKAR: return "Dagitima Cikarildi";
        case ISLEM_TESLIM_ET: return "Teslim Edildi";
        default: return "Bilinmeyen Islem";
    }
}

/* Kapasite doldugunda en eski (dipteki) islem unutulur; sahibi oldugu kargo serbest birakilir. */
static void en_eski_islemi_unut(IslemYigiti *y) {
    if (y->boyut == 0) {
        return;
    }
    if (y->dizi[0].kargo_sahibi_mi && y->dizi[0].kargo != NULL) {
        kargo_yok_et(y->dizi[0].kargo);
    }
    memmove(&y->dizi[0], &y->dizi[1], (y->boyut - 1) * sizeof(IslemKaydi));
    y->boyut--;
}

int yigit_push(IslemYigiti *y, IslemTipi tip, Kargo *kargo, int kargo_sahibi_mi) {
    if (y == NULL || kargo == NULL) {
        return 0;
    }

    if (y->boyut >= y->azami_boyut) {
        en_eski_islemi_unut(y);
    }

    if (y->boyut == y->kapasite) {
        size_t yeni_kapasite = y->kapasite * 2;
        IslemKaydi *yeni_dizi;
        if (yeni_kapasite > y->azami_boyut) {
            yeni_kapasite = y->azami_boyut;
        }
        yeni_dizi = (IslemKaydi *)realloc(y->dizi, yeni_kapasite * sizeof(IslemKaydi));
        if (yeni_dizi == NULL) {
            return 0;
        }
        y->dizi = yeni_dizi;
        y->kapasite = yeni_kapasite;
    }

    y->dizi[y->boyut].tip = tip;
    y->dizi[y->boyut].kargo = kargo;
    y->dizi[y->boyut].kargo_sahibi_mi = kargo_sahibi_mi;
    y->boyut++;
    return 1;
}

int yigit_pop(IslemYigiti *y, IslemKaydi *cikti) {
    if (y == NULL || y->boyut == 0) {
        return 0;
    }
    y->boyut--;
    if (cikti != NULL) {
        *cikti = y->dizi[y->boyut];
    }
    return 1;
}

const IslemKaydi *yigit_peek(const IslemYigiti *y) {
    if (y == NULL || y->boyut == 0) {
        return NULL;
    }
    return &y->dizi[y->boyut - 1];
}

int yigit_bos_mu(const IslemYigiti *y) {
    return y == NULL || y->boyut == 0;
}

int yigit_takip_var_mi(const IslemYigiti *y, const char *takip_no) {
    size_t i;
    if (y == NULL || takip_no == NULL || takip_no[0] == '\0') {
        return 0;
    }
    for (i = 0; i < y->boyut; i++) {
        if (y->dizi[i].kargo != NULL &&
            metin_esit_duyarsiz(y->dizi[i].kargo->takip_no, takip_no)) {
            return 1;
        }
    }
    return 0;
}

void yigit_yazdir(const IslemYigiti *y, size_t limit) {
    size_t i;
    size_t gosterilen = 0;

    if (yigit_bos_mu(y)) {
        printf("[BILGI] Islem gecmisi yigiti bos (geri alinacak islem yok).\n");
        return;
    }

    printf("=== ISLEM GECMISI YIGITI (STACK - LIFO) | Boyut: %zu / %zu ===\n", y->boyut, y->azami_boyut);
    for (i = y->boyut; i > 0; i--) {
        const IslemKaydi *k = &y->dizi[i - 1];
        if (limit > 0 && gosterilen >= limit) {
            printf("  ... (%zu islem daha)\n", i);
            break;
        }
        printf("  %s [%zu] %-20s : %s (%s)\n",
               (i == y->boyut) ? "TEPE>" : "     ",
               i - 1, islem_tipi_metin(k->tip), k->kargo->takip_no, kargo_tip_adi(k->kargo));
        gosterilen++;
    }
}

void yigit_yok_et(IslemYigiti *y) {
    size_t i;
    if (y == NULL) {
        return;
    }
    for (i = 0; i < y->boyut; i++) {
        if (y->dizi[i].kargo_sahibi_mi && y->dizi[i].kargo != NULL) {
            kargo_yok_et(y->dizi[i].kargo);
        }
    }
    free(y->dizi);
    free(y);
}
