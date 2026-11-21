#define BELLEK_IZLEYICI_IC
#include "bellek_izleyici.h"

#ifdef malloc
#undef malloc
#endif
#ifdef calloc
#undef calloc
#endif
#ifdef realloc
#undef realloc
#endif
#ifdef free
#undef free
#endif

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IZ_KOVA_SAYISI 131071U

typedef struct IzKayit {
    uintptr_t adres;
    size_t boyut;
    const char *dosya;
    int satir;
    struct IzKayit *sonraki;
} IzKayit;

static IzKayit *iz_tablo[IZ_KOVA_SAYISI];
static unsigned long long toplam_ayirma_sayisi = 0;
static unsigned long long toplam_serbest_sayisi = 0;
static unsigned long long toplam_realloc_sayisi = 0;
static unsigned long long toplam_ayrilan_bayt = 0;
static unsigned long long aktif_bayt = 0;
static unsigned long long tepe_bayt = 0;
static unsigned long long aktif_blok = 0;
static unsigned long long gecersiz_free_sayisi = 0;

static size_t adres_hash(uintptr_t v) {
    v = (v >> 4) ^ (v >> 13);
    return (size_t)(v % IZ_KOVA_SAYISI);
}

static void kayit_ekle(uintptr_t addr, size_t boyut, const char *dosya, int satir) {
    size_t idx;
    IzKayit *k;

    if (addr == 0) {
        return;
    }

    idx = adres_hash(addr);
    k = (IzKayit *)malloc(sizeof(IzKayit));
    if (k == NULL) {
        return;
    }
    k->adres = addr;
    k->boyut = boyut;
    k->dosya = dosya;
    k->satir = satir;
    k->sonraki = iz_tablo[idx];
    iz_tablo[idx] = k;

    aktif_blok++;
    aktif_bayt += boyut;
    toplam_ayrilan_bayt += boyut;
    if (aktif_bayt > tepe_bayt) {
        tepe_bayt = aktif_bayt;
    }
}

static int kayit_cikar(uintptr_t addr, size_t *cikan_boyut) {
    size_t idx = adres_hash(addr);
    IzKayit *cur = iz_tablo[idx];
    IzKayit *onceki = NULL;

    while (cur != NULL) {
        if (cur->adres == addr) {
            if (onceki == NULL) {
                iz_tablo[idx] = cur->sonraki;
            } else {
                onceki->sonraki = cur->sonraki;
            }
            if (cikan_boyut != NULL) {
                *cikan_boyut = cur->boyut;
            }
            if (aktif_blok > 0) aktif_blok--;
            if (aktif_bayt >= cur->boyut) aktif_bayt -= cur->boyut;
            free(cur);
            return 1;
        }
        onceki = cur;
        cur = cur->sonraki;
    }
    return 0;
}

void *iz_malloc(size_t boyut, const char *dosya, int satir) {
    void *p = malloc(boyut);
    if (p != NULL) {
        toplam_ayirma_sayisi++;
        kayit_ekle((uintptr_t)p, boyut, dosya, satir);
    }
    return p;
}

void *iz_calloc(size_t adet, size_t boyut, const char *dosya, int satir) {
    void *p = calloc(adet, boyut);
    if (p != NULL) {
        toplam_ayirma_sayisi++;
        kayit_ekle((uintptr_t)p, adet * boyut, dosya, satir);
    }
    return p;
}

void *iz_realloc(void *ptr, size_t yeni_boyut, const char *dosya, int satir) {
    size_t eski_boyut = 0;
    uintptr_t eski_addr;
    void *yeni_p;

    if (ptr == NULL) {
        return iz_malloc(yeni_boyut, dosya, satir);
    }
    if (yeni_boyut == 0) {
        iz_free(ptr, dosya, satir);
        return NULL;
    }

    eski_addr = (uintptr_t)ptr;
    yeni_p = realloc(ptr, yeni_boyut);
    if (yeni_p != NULL) {
        toplam_realloc_sayisi++;
        if (kayit_cikar(eski_addr, &eski_boyut)) {
            toplam_serbest_sayisi++;
        }
        toplam_ayirma_sayisi++;
        kayit_ekle((uintptr_t)yeni_p, yeni_boyut, dosya, satir);
    }
    return yeni_p;
}

void iz_free(void *ptr, const char *dosya, int satir) {
    if (ptr == NULL) {
        return;
    }
    if (!kayit_cikar((uintptr_t)ptr, NULL)) {
        gecersiz_free_sayisi++;
        fprintf(stderr, "[BELLEK UYARISI] Izlenmeyen veya cift free: %s:%d\n",
                dosya, satir);
        free(ptr);
        return;
    }
    toplam_serbest_sayisi++;
    free(ptr);
}

int bellek_rapor_yazdir(void) {
    size_t i;
    size_t gosterilen = 0;

    printf("\n============================================================\n");
    printf("   DINAMIK BELLEK VE SIZINTI DOGRULAMA RAPORU (HEAP CHECK)\n");
    printf("============================================================\n");
    printf("  Toplam Ayirma (alloc/realloc) : %llu blok\n", toplam_ayirma_sayisi);
    printf("  Toplam Serbest Birakma (free) : %llu blok\n", toplam_serbest_sayisi);
    printf("  Toplam Yeniden Boyutlama      : %llu islem\n", toplam_realloc_sayisi);
    printf("  Toplam Kullanilan Bellek      : %llu bayt\n", toplam_ayrilan_bayt);
    printf("  Tepe Anlik Bellek (Peak Heap) : %llu bayt\n", tepe_bayt);
    printf("  Gecersiz / Cift Free Sayisi   : %llu\n", gecersiz_free_sayisi);
    printf("  Sizan Aktif Blok / Bayt       : %llu blok / %llu bayt\n",
           aktif_blok, aktif_bayt);

    if (aktif_blok > 0) {
        printf("  [UYARI] Serbest birakilmayan bloklar:\n");
        for (i = 0; i < IZ_KOVA_SAYISI && gosterilen < 10; i++) {
            IzKayit *cur = iz_tablo[i];
            while (cur != NULL && gosterilen < 10) {
                printf("    - %zu bayt (%s:%d)\n", cur->boyut, cur->dosya, cur->satir);
                cur = cur->sonraki;
                gosterilen++;
            }
        }
    } else if (gecersiz_free_sayisi == 0) {
        printf("  [SONUC] BELLEK SIZINTISI YOK (0 bayt sizinti, tum bloklar iade edildi).\n");
    }
    printf("============================================================\n");
    return (aktif_blok == 0 && gecersiz_free_sayisi == 0) ? 1 : 0;
}
