#include "hash_tablosu.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

static int asal_mi(size_t n) {
    size_t i;
    if (n < 2) return 0;
    if (n == 2 || n == 3) return 1;
    if (n % 2 == 0 || n % 3 == 0) return 0;
    for (i = 5; i * i <= n; i += 6) {
        if (n % i == 0 || n % (i + 2) == 0) {
            return 0;
        }
    }
    return 1;
}

static size_t sonraki_asal(size_t n) {
    if (n <= 2) return 2;
    if (n % 2 == 0) n++;
    while (!asal_mi(n)) {
        n += 2;
    }
    return n;
}

/* DJB2 Hash Fonksiyonu (buyuk/kucuk harf duyarsiz) */
static size_t hash_indeks_hesapla(const char *anahtar, size_t kapasite) {
    unsigned long hash = 5381UL;
    unsigned char c;

    while (*anahtar != '\0') {
        c = (unsigned char)tolower((unsigned char)*anahtar);
        hash = ((hash << 5) + hash) + c;
        anahtar++;
    }
    return (size_t)(hash % kapasite);
}

HashTablosu *hash_olustur(size_t baslangic_kapasite) {
    HashTablosu *ht;
    size_t kapasite = sonraki_asal(baslangic_kapasite < 17 ? 17 : baslangic_kapasite);

    ht = (HashTablosu *)malloc(sizeof(HashTablosu));
    if (ht == NULL) {
        return NULL;
    }

    ht->kovalar = (HashDugum **)calloc(kapasite, sizeof(HashDugum *));
    if (ht->kovalar == NULL) {
        free(ht);
        return NULL;
    }

    ht->kapasite = kapasite;
    ht->eleman_sayisi = 0;
    ht->cakisma_sayisi = 0;
    return ht;
}

int hash_ekle(HashTablosu *ht, Kargo *kargo) {
    size_t indeks;
    HashDugum *gecici;
    HashDugum *yeni;

    if (ht == NULL || kargo == NULL || kargo->takip_no[0] == '\0') {
        return 0;
    }

    /* TODO (Final Surumu): Doluluk orani 0.75'i astiginda 10.000+ kayit icin
     * dinamik yeniden boyutlandirma (rehashing) eklenecektir. */
    indeks = hash_indeks_hesapla(kargo->takip_no, ht->kapasite);
    gecici = ht->kovalar[indeks];

    while (gecici != NULL) {
        if (metin_esit_duyarsiz(gecici->veri->takip_no, kargo->takip_no)) {
            return 0;
        }
        gecici = gecici->sonraki;
    }

    yeni = (HashDugum *)malloc(sizeof(HashDugum));
    if (yeni == NULL) {
        return 0;
    }

    if (ht->kovalar[indeks] != NULL) {
        ht->cakisma_sayisi++;
    }

    yeni->veri = kargo;
    yeni->sonraki = ht->kovalar[indeks];
    ht->kovalar[indeks] = yeni;
    ht->eleman_sayisi++;
    return 1;
}

Kargo *hash_ara(const HashTablosu *ht, const char *takip_no) {
    size_t indeks;
    HashDugum *gecici;

    if (ht == NULL || takip_no == NULL || takip_no[0] == '\0') {
        return NULL;
    }

    indeks = hash_indeks_hesapla(takip_no, ht->kapasite);
    gecici = ht->kovalar[indeks];
    while (gecici != NULL) {
        if (metin_esit_duyarsiz(gecici->veri->takip_no, takip_no)) {
            return gecici->veri;
        }
        gecici = gecici->sonraki;
    }
    return NULL;
}

int hash_sil(HashTablosu *ht, const char *takip_no) {
    size_t indeks;
    HashDugum *gecici;
    HashDugum *onceki = NULL;

    if (ht == NULL || takip_no == NULL || takip_no[0] == '\0') {
        return 0;
    }

    indeks = hash_indeks_hesapla(takip_no, ht->kapasite);
    gecici = ht->kovalar[indeks];

    while (gecici != NULL) {
        if (metin_esit_duyarsiz(gecici->veri->takip_no, takip_no)) {
            if (onceki == NULL) {
                ht->kovalar[indeks] = gecici->sonraki;
            } else {
                onceki->sonraki = gecici->sonraki;
            }
            free(gecici);
            ht->eleman_sayisi--;
            return 1;
        }
        onceki = gecici;
        gecici = gecici->sonraki;
    }
    return 0;
}

double hash_doluluk_orani(const HashTablosu *ht) {
    if (ht == NULL || ht->kapasite == 0) {
        return 0.0;
    }
    return (double)ht->eleman_sayisi / (double)ht->kapasite;
}

void hash_istatistik_yazdir(const HashTablosu *ht) {
    size_t i;
    size_t dolu_kova = 0;
    size_t max_zincir = 0;

    if (ht == NULL) {
        return;
    }

    for (i = 0; i < ht->kapasite; i++) {
        size_t zincir = 0;
        HashDugum *d = ht->kovalar[i];
        if (d != NULL) {
            dolu_kova++;
        }
        while (d != NULL) {
            zincir++;
            d = d->sonraki;
        }
        if (zincir > max_zincir) {
            max_zincir = zincir;
        }
    }

    printf("  [Hash Tablosu] Kapasite (Kova): %zu | Kayit: %zu | Doluluk: %.3f\n",
           ht->kapasite, ht->eleman_sayisi, hash_doluluk_orani(ht));
    printf("                 Dolu Kova: %zu | Toplam Cakisma: %zu | Maks Zincir: %zu\n",
           dolu_kova, ht->cakisma_sayisi, max_zincir);
}

void hash_kova_gorsellestir(const HashTablosu *ht, size_t max_dolu_kova) {
    size_t i;
    size_t gosterilen = 0;

    if (ht == NULL || ht->eleman_sayisi == 0) {
        printf("[BILGI] Hash tablosu bos.\n");
        return;
    }

    printf("\n=== HASH TABLOSU ZINCIRLEME GORUNUMU (Ilk %zu Dolu Kova) ===\n",
           max_dolu_kova);
    for (i = 0; i < ht->kapasite && gosterilen < max_dolu_kova; i++) {
        HashDugum *d = ht->kovalar[i];
        if (d != NULL) {
            printf("  Kova[%03zu] -> ", i);
            while (d != NULL) {
                printf("[%s]", d->veri->takip_no);
                if (d->sonraki != NULL) {
                    printf(" -> ");
                }
                d = d->sonraki;
            }
            printf(" -> NULL\n");
            gosterilen++;
        }
    }
}

void hash_yok_et(HashTablosu *ht) {
    size_t i;

    if (ht == NULL) {
        return;
    }

    for (i = 0; i < ht->kapasite; i++) {
        HashDugum *gecici = ht->kovalar[i];
        while (gecici != NULL) {
            HashDugum *sonraki = gecici->sonraki;
            free(gecici);
            gecici = sonraki;
        }
    }
    free(ht->kovalar);
    free(ht);
}
