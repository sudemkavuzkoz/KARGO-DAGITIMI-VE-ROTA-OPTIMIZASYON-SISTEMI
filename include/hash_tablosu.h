#ifndef HASH_TABLOSU_H
#define HASH_TABLOSU_H

#include "kargo.h"
#include <stddef.h>

/**
 * Hash Tablosu Zincirleme (Separate Chaining) Dugumu
 */
typedef struct HashDugum {
    Kargo *veri;
    struct HashDugum *sonraki;
} HashDugum;

/**
 * Dinamik Boyutlanan Hash Tablosu (Takip Numarasi -> Kargo* O(1) Arama)
 */
typedef struct HashTablosu {
    HashDugum **kovalar;
    size_t kapasite;
    size_t eleman_sayisi;
    size_t cakisma_sayisi;
    size_t rehash_sayisi;
} HashTablosu;

HashTablosu *hash_olustur(size_t baslangic_kapasite);
int hash_yeniden_boyutlandir(HashTablosu *ht, size_t yeni_kapasite);
int hash_ekle(HashTablosu *ht, Kargo *kargo);
Kargo *hash_ara(const HashTablosu *ht, const char *takip_no);
int hash_sil(HashTablosu *ht, const char *takip_no);
double hash_doluluk_orani(const HashTablosu *ht);
void hash_istatistik_yazdir(const HashTablosu *ht);
void hash_kova_gorsellestir(const HashTablosu *ht, size_t max_dolu_kova);
void hash_yok_et(HashTablosu *ht);

#endif /* HASH_TABLOSU_H */
