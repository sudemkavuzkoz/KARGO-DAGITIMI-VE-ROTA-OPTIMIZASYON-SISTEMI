#ifndef TRIE_H
#define TRIE_H

#include "kargo.h"
#include <stddef.h>

/**
 * Trie Dugumundeki Kargo Kayit Listesi Dugumu
 * Ayni alici adina veya sehir anahtarina sahip birden fazla kargo tutulabilir.
 */
typedef struct TrieKargoDugumu {
    Kargo *veri;
    struct TrieKargoDugumu *sonraki;
} TrieKargoDugumu;

/**
 * Bagli Cocuk / Kardes Temsilli Trie (Onek Agaci) Dugumu
 * Sabit 256'lik dizi yerine dinamik isaretcilerle bellek verimliligi saglar.
 */
typedef struct TrieDugum {
    char karakter;
    struct TrieDugum *ilk_cocuk;
    struct TrieDugum *sonraki_kardes;
    TrieKargoDugumu *kargolar;
} TrieDugum;

/**
 * Ileri Veri Yapisi (Bolum 7 Ek Puan): Trie (Prefix Tree)
 * Alici adina gore O(L) (L = onek uzunlugu) surede hizli onek arama saglar.
 */
typedef struct Trie {
    TrieDugum *kok;
    size_t dugum_sayisi;
    size_t kayit_sayisi;
} Trie;

Trie *trie_olustur(void);
int trie_ekle(Trie *t, const char *anahtar, Kargo *kargo);
int trie_sil(Trie *t, const char *anahtar, const Kargo *kargo);
size_t trie_on_ek_ara(const Trie *t, const char *on_ek, Kargo **sonuclar, size_t max_sonuc);
void trie_gorsellestir(const Trie *t, size_t max_derinlik, size_t max_satir);
void trie_yok_et(Trie *t);

#endif /* TRIE_H */
