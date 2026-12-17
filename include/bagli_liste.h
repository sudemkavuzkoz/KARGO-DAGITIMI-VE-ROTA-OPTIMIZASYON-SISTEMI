#ifndef BAGLI_LISTE_H
#define BAGLI_LISTE_H

#include "kargo.h"
#include <stddef.h>

/**
 * Cift Yonlu Bagli Liste Dugumu
 */
typedef struct ListeDugum {
    Kargo *veri;
    struct ListeDugum *onceki;
    struct ListeDugum *sonraki;
} ListeDugum;

/**
 * Cift Yonlu Bagli Liste (Tum Kargolarin Ana Deposu)
 */
typedef struct BagliListe {
    ListeDugum *bas;
    ListeDugum *son;
    size_t boyut;
} BagliListe;

BagliListe *bagli_liste_olustur(void);
int bagli_liste_ekle_sona(BagliListe *liste, Kargo *kargo);
int bagli_liste_ekle_basa(BagliListe *liste, Kargo *kargo);
/* indeks: 0 = basa, boyut veya ustu = sona, aradaki degerler = araya (0 tabanli) */
int bagli_liste_ekle_araya(BagliListe *liste, size_t indeks, Kargo *kargo);
Kargo *bagli_liste_ara(const BagliListe *liste, const char *takip_no);
int bagli_liste_sil(BagliListe *liste, const char *takip_no, int nesneyi_yok_et);
void bagli_liste_yazdir(const BagliListe *liste, size_t limit);
void bagli_liste_duruma_gore_yazdir(const BagliListe *liste, KargoDurumu durum, size_t limit);
void bagli_liste_yok_et(BagliListe *liste, int nesneleri_yok_et);

#endif /* BAGLI_LISTE_H */
