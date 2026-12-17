#ifndef SIRALAMA_H
#define SIRALAMA_H

#include "bagli_liste.h"
#include "kargo.h"
#include <stddef.h>

/**
 * Kargo dizisi siralama kriterleri
 */
typedef enum {
    SIRALA_UCRET_ARTAN = 1,
    SIRALA_UCRET_AZALAN = 2,
    SIRALA_AGIRLIK_ARTAN = 3,
    SIRALA_TAKIP_NO_ARTAN = 4,
    SIRALA_ONCELIK_ARTAN = 5
} SiralaKriter;

/**
 * Algoritma basarim olcum sonucu (deneysel analiz icin)
 */
typedef struct SiralaMetrik {
    double sure_ms;
    unsigned long long karsilastirma_sayisi;
    unsigned long long tasima_sayisi;
} SiralaMetrik;

/* Yuksek cozunurluklu zaman olcumu (milisaniye) */
double yuksek_cozunurluk_ms(void);

/* BagliListe icerigini siralama icin Kargo* isaretci dizisine kopyalar */
Kargo **bagli_liste_diziye_kopyala(const BagliListe *liste, size_t *out_boyut);

/* Sifirdan yazilan 4 farkli siralama algoritmasi */
void siralama_insertion_sort(Kargo **dizi, size_t n, SiralaKriter kriter, SiralaMetrik *metrik);
void siralama_quicksort(Kargo **dizi, size_t n, SiralaKriter kriter, SiralaMetrik *metrik);
int  siralama_mergesort(Kargo **dizi, size_t n, SiralaKriter kriter, SiralaMetrik *metrik);
void siralama_heapsort(Kargo **dizi, size_t n, SiralaKriter kriter, SiralaMetrik *metrik);

/**
 * Ikili Arama (Binary Search) - O(log n)
 * Dizinin ilgili kritere gore ARTAN sirali olmasi gerekir.
 *  - siralama_ikili_arama_takip_no : SIRALA_TAKIP_NO_ARTAN ile sirali dizide takip no arar (bulunamazsa -1).
 *  - siralama_ikili_arama_ucret_alt_sinir : SIRALA_UCRET_ARTAN ile sirali dizide ucret >= deger olan ilk indeksi doner.
 */
long siralama_ikili_arama_takip_no(Kargo *const *sirali, size_t n, const char *takip_no, SiralaMetrik *metrik);
size_t siralama_ikili_arama_ucret_alt_sinir(Kargo *const *sirali, size_t n, double ucret, SiralaMetrik *metrik);

/* 1.000 / 10.000 / 100.000 kayit uzerinde kapsamli karsilastirma ve CSV raporu */
int performans_deneyi_calistir(const char *cikti_csv_yolu, int insertion_100k_dahil);

#endif /* SIRALAMA_H */
