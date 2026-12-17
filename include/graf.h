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
 * Dijkstra en kisa yol arama sonucu.
 * yol_sehirleri dizisi basarili aramada dinamik olarak ayrilir;
 * kullanimdan sonra graf_rota_sonucu_temizle() cagrilmalidir.
 */
typedef struct RotaSonucu {
    int bulundu;
    double toplam_mesafe_km;
    size_t adim_sayisi;
    SehirDugumu **yol_sehirleri;
} RotaSonucu;

/**
 * Minimum Kapsayan Agac (MST) kenar bilgisi ve sonucu.
 */
typedef struct MstKenarBilgisi {
    char kaynak[48];
    char hedef[48];
    double mesafe_km;
} MstKenarBilgisi;

typedef struct MstSonucu {
    size_t kenar_sayisi;
    double toplam_mesafe_km;
    int tum_ag_bagli_mi;
    MstKenarBilgisi *kenarlar;
} MstSonucu;

/**
 * Komsuluk Listesi Tabanli Agirlikli Graf
 * IRaporlanabilir arayuzunu uygular.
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

/* En Kisa Yol (Dijkstra) ve Minimum Kapsayan Agac (MST - Prim / Kruskal) */
int graf_dijkstra_en_kisa_yol(const SehirGrafi *g, const char *baslangic,
                              const char *varis, RotaSonucu *sonuc);
void graf_rota_sonucu_temizle(RotaSonucu *sonuc);
void graf_dijkstra_yazdir(const SehirGrafi *g, const char *baslangic, const char *varis);

int graf_mst_kruskal(const SehirGrafi *g, MstSonucu *sonuc);
int graf_mst_prim(const SehirGrafi *g, const char *baslangic_ad, MstSonucu *sonuc);
void graf_mst_sonucu_yazdir(const MstSonucu *sonuc, const char *algoritma_adi);
void graf_mst_sonucu_temizle(MstSonucu *sonuc);

/**
 * Graf dolasma (traversal) sonucu: BFS (Genislik Oncelikli) ve DFS (Derinlik Oncelikli).
 * sehirler[] ziyaret sirasini, seviye[] BFS'te baslangictan itibaren AKTARMA (hop) sayisini,
 * DFS'te ise DFS agacindaki derinligi tutar. graf_dolasim_temizle() ile serbest birakilir.
 */
typedef struct DolasimSonucu {
    size_t sayi;
    SehirDugumu **sehirler;
    int *seviye;
} DolasimSonucu;

int graf_bfs(const SehirGrafi *g, const char *baslangic, DolasimSonucu *sonuc);
int graf_dfs(const SehirGrafi *g, const char *baslangic, DolasimSonucu *sonuc);
void graf_dolasim_yazdir(const DolasimSonucu *sonuc, const char *algoritma_adi, const char *baslangic);
void graf_dolasim_temizle(DolasimSonucu *sonuc);

void graf_yazdir(const SehirGrafi *g);
const IRaporlanabilir *graf_rapor_arayuzu(const SehirGrafi *g);
void graf_yok_et(SehirGrafi *g);

#endif /* GRAF_H */
