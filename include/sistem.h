#ifndef SISTEM_H
#define SISTEM_H

#include "bagli_liste.h"
#include "dosya_islemleri.h"
#include "graf.h"
#include "hash_tablosu.h"
#include "oncelik_kuyrugu.h"

#define VARSAYILAN_ROTA_DOSYASI  "veri/rotalar.csv"
#define VARSAYILAN_KARGO_DOSYASI "veri/kargolar.csv"

/**
 * Tum veri yapilarini ve temel islemleri koordine eden sistem yapisi (Ara Surum v0.5).
 */
typedef struct KargoSistemi {
    BagliListe *kargo_listesi;
    HashTablosu *hash_tablosu;
    OncelikKuyrugu *oncelik_kuyrugu;
    SehirGrafi *graf;
    unsigned long sonraki_kayit_sirasi;
    char rota_dosyasi[256];
    char kargo_dosyasi[256];
} KargoSistemi;

KargoSistemi *sistem_olustur(const char *rota_dosyasi, const char *kargo_dosyasi);
void sistem_calistir(KargoSistemi *sys);
void sistem_yok_et(KargoSistemi *sys);

#endif /* SISTEM_H */
