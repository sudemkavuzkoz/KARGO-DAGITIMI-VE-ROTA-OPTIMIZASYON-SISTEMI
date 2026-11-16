#ifndef GRAF_H
#define GRAF_H

#include "arayuz.h"
#include "ortak.h"
#include <stddef.h>

typedef struct SehirDugumu SehirDugumu;

/**
 * Graf Komsuluk Listesi Kenar (Rota) Dugumu
 */
typedef struct Kenar {
    SehirDugumu *hedef;
    double mesafe_km;
    struct Kenar *sonraki;
} Kenar;

/**
 * Graf Dugumu (Sehir / Dagitim Merkezi)
 */
struct SehirDugumu {
    int id;
    char ad[48];
    Kenar *komsu_basi;
    struct SehirDugumu *sonraki;
};

/**
 * Komsuluk Listesi Tabanli Agirlikli Graf
 * IRaporlanabilir arayuzunu uygular.
 *
 * TODO (Final Surumu): Dijkstra en kisa yol algoritmasi ve
 * Minimum Kapsayan Agac (MST - Prim/Kruskal) fonksiyonlari eklenecektir.
 */
typedef struct SehirGrafi {
    SehirDugumu *sehir_basi;
    size_t sehir_sayisi;
    size_t kenar_sayisi;
    int sonraki_id;
    IRaporlanabilir rapor_arayuzu;
} SehirGrafi;

SehirGrafi *graf_olustur(void);
SehirDugumu *graf_sehir_ekle(SehirGrafi *g, const char *ad);
SehirDugumu *graf_sehir_ara(const SehirGrafi *g, const char *ad);
int graf_sehir_sil(SehirGrafi *g, const char *ad);

int graf_rota_ekle(SehirGrafi *g, const char *sehir1, const char *sehir2,
                   double mesafe_km, int cift_yonlu);
Kenar *graf_rota_ara(const SehirGrafi *g, const char *sehir1, const char *sehir2);
int graf_rota_sil(SehirGrafi *g, const char *sehir1, const char *sehir2, int cift_yonlu);

void graf_yazdir(const SehirGrafi *g);
const IRaporlanabilir *graf_rapor_arayuzu(const SehirGrafi *g);
void graf_yok_et(SehirGrafi *g);

#endif /* GRAF_H */
