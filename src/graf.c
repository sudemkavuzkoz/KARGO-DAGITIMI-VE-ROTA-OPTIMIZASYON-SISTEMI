#include "graf.h"

#include <float.h>
#include <stdio.h>
#include <stdlib.h>

/* =========================================================================
 * IRaporlanabilir Arayuzu Uygulamasi (SehirGrafi icin)
 * ========================================================================= */

static const char *graf_rapor_tur_adi(const void *nesne) {
    (void)nesne;
    return "Dagitim Agi Grafi";
}

static void graf_rapor_ozet(const void *nesne) {
    const SehirGrafi *g = (const SehirGrafi *)nesne;
    if (g == NULL) {
        return;
    }
    printf("  [Dagitim Agi] Sehir (Dugum): %zu | Baglanti (Kenar): %zu\n",
           g->sehir_sayisi, g->kenar_sayisi);
}

static void graf_rapor_detayli(const void *nesne) {
    const SehirGrafi *g = (const SehirGrafi *)nesne;
    graf_yazdir(g);
}

static int graf_rapor_csv_satir(const void *nesne, char *tampon, size_t boyut) {
    const SehirGrafi *g = (const SehirGrafi *)nesne;
    int yazilan;
    if (g == NULL || tampon == NULL || boyut == 0) {
        return 0;
    }
    yazilan = snprintf(tampon, boyut, "GRAF,%zu,%zu", g->sehir_sayisi, g->kenar_sayisi);
    return (yazilan > 0 && (size_t)yazilan < boyut) ? 1 : 0;
}

static const IRaporlanabilirVTable GRAF_RAPOR_VTABLE = {
    graf_rapor_tur_adi,
    graf_rapor_ozet,
    graf_rapor_detayli,
    graf_rapor_csv_satir
};

/* =========================================================================
 * Yardimci Tek Yonlu Kenar Ekleme / Silme
 * ========================================================================= */

static int tek_yonlu_kenar_ekle(SehirGrafi *g, SehirDugumu *kaynak,
                                SehirDugumu *hedef, double mesafe_km) {
    Kenar *gecici = kaynak->komsu_basi;
    Kenar *yeni;

    while (gecici != NULL) {
        if (gecici->hedef == hedef) {
            gecici->mesafe_km = mesafe_km;
            return 1;
        }
        gecici = gecici->sonraki;
    }

    yeni = (Kenar *)malloc(sizeof(Kenar));
    if (yeni == NULL) {
        return 0;
    }
    yeni->hedef = hedef;
    yeni->mesafe_km = mesafe_km;
    yeni->sonraki = kaynak->komsu_basi;
    kaynak->komsu_basi = yeni;
    g->kenar_sayisi++;
    return 1;
}

static int tek_yonlu_kenar_sil(SehirGrafi *g, SehirDugumu *kaynak, const SehirDugumu *hedef) {
    Kenar *gecici = kaynak->komsu_basi;
    Kenar *onceki = NULL;

    while (gecici != NULL) {
        if (gecici->hedef == hedef) {
            if (onceki == NULL) {
                kaynak->komsu_basi = gecici->sonraki;
            } else {
                onceki->sonraki = gecici->sonraki;
            }
            free(gecici);
            g->kenar_sayisi--;
            return 1;
        }
        onceki = gecici;
        gecici = gecici->sonraki;
    }
    return 0;
}

/* =========================================================================
 * Graf Temel Islemleri (Ekleme, Arama, Silme, Listeleme)
 * ========================================================================= */

SehirGrafi *graf_olustur(void) {
    SehirGrafi *g = (SehirGrafi *)malloc(sizeof(SehirGrafi));
    if (g == NULL) {
        return NULL;
    }
    g->sehir_basi = NULL;
    g->sehir_sayisi = 0;
    g->kenar_sayisi = 0;
    g->sonraki_id = 1;
    arayuz_baslat(&g->rapor_arayuzu, &GRAF_RAPOR_VTABLE, g);
    return g;
}

SehirDugumu *graf_sehir_ara(const SehirGrafi *g, const char *ad) {
    SehirDugumu *gecici;

    if (g == NULL || ad == NULL || ad[0] == '\0') {
        return NULL;
    }

    gecici = g->sehir_basi;
    while (gecici != NULL) {
        if (metin_esit_turkce_duyarsiz(gecici->ad, ad)) {
            return gecici;
        }
        gecici = gecici->sonraki;
    }
    return NULL;
}

SehirDugumu *graf_sehir_ekle(SehirGrafi *g, const char *ad) {
    SehirDugumu *mevcut;
    SehirDugumu *yeni;
    SehirDugumu *son;

    if (g == NULL || ad == NULL || ad[0] == '\0') {
        return NULL;
    }

    mevcut = graf_sehir_ara(g, ad);
    if (mevcut != NULL) {
        return mevcut;
    }

    yeni = (SehirDugumu *)malloc(sizeof(SehirDugumu));
    if (yeni == NULL) {
        return NULL;
    }

    yeni->id = g->sonraki_id++;
    guvenli_strncpy(yeni->ad, ad, sizeof(yeni->ad));
    yeni->komsu_basi = NULL;
    yeni->sonraki = NULL;

    if (g->sehir_basi == NULL) {
        g->sehir_basi = yeni;
    } else {
        son = g->sehir_basi;
        while (son->sonraki != NULL) {
            son = son->sonraki;
        }
        son->sonraki = yeni;
    }
    g->sehir_sayisi++;
    return yeni;
}

int graf_sehir_sil(SehirGrafi *g, const char *ad) {
    SehirDugumu *hedef_sehir;
    SehirDugumu *gecici;
    SehirDugumu *onceki = NULL;
    Kenar *k;

    if (g == NULL || ad == NULL) {
        return 0;
    }

    hedef_sehir = graf_sehir_ara(g, ad);
    if (hedef_sehir == NULL) {
        return 0;
    }

    /* Diger tum sehirlerden bu sehre gelen kenarlari temizle */
    gecici = g->sehir_basi;
    while (gecici != NULL) {
        if (gecici != hedef_sehir) {
            tek_yonlu_kenar_sil(g, gecici, hedef_sehir);
        }
        gecici = gecici->sonraki;
    }

    /* Bu sehirden cikan tum kenarlari serbest birak */
    k = hedef_sehir->komsu_basi;
    while (k != NULL) {
        Kenar *sonraki_k = k->sonraki;
        free(k);
        g->kenar_sayisi--;
        k = sonraki_k;
    }

    /* Sehri ana listeden cikar */
    gecici = g->sehir_basi;
    while (gecici != NULL) {
        if (gecici == hedef_sehir) {
            if (onceki == NULL) {
                g->sehir_basi = gecici->sonraki;
            } else {
                onceki->sonraki = gecici->sonraki;
            }
            free(gecici);
            g->sehir_sayisi--;
            return 1;
        }
        onceki = gecici;
        gecici = gecici->sonraki;
    }
    return 0;
}

int graf_rota_ekle(SehirGrafi *g, const char *sehir1, const char *sehir2,
                   double mesafe_km, int cift_yonlu) {
    SehirDugumu *s1;
    SehirDugumu *s2;

    if (g == NULL || sehir1 == NULL || sehir2 == NULL || mesafe_km <= 0.0) {
        return 0;
    }
    if (metin_esit_turkce_duyarsiz(sehir1, sehir2)) {
        return 0;
    }

    s1 = graf_sehir_ekle(g, sehir1);
    s2 = graf_sehir_ekle(g, sehir2);
    if (s1 == NULL || s2 == NULL) {
        return 0;
    }

    if (!tek_yonlu_kenar_ekle(g, s1, s2, mesafe_km)) {
        return 0;
    }
    if (cift_yonlu) {
        if (!tek_yonlu_kenar_ekle(g, s2, s1, mesafe_km)) {
            return 0;
        }
    }
    return 1;
}

Kenar *graf_rota_ara(const SehirGrafi *g, const char *sehir1, const char *sehir2) {
    SehirDugumu *s1;
    SehirDugumu *s2;
    Kenar *k;

    if (g == NULL || sehir1 == NULL || sehir2 == NULL) {
        return NULL;
    }

    s1 = graf_sehir_ara(g, sehir1);
    s2 = graf_sehir_ara(g, sehir2);
    if (s1 == NULL || s2 == NULL) {
        return NULL;
    }

    k = s1->komsu_basi;
    while (k != NULL) {
        if (k->hedef == s2) {
            return k;
        }
        k = k->sonraki;
    }
    return NULL;
}

int graf_rota_sil(SehirGrafi *g, const char *sehir1, const char *sehir2, int cift_yonlu) {
    SehirDugumu *s1;
    SehirDugumu *s2;
    int silindi;

    if (g == NULL || sehir1 == NULL || sehir2 == NULL) {
        return 0;
    }

    s1 = graf_sehir_ara(g, sehir1);
    s2 = graf_sehir_ara(g, sehir2);
    if (s1 == NULL || s2 == NULL) {
        return 0;
    }

    silindi = tek_yonlu_kenar_sil(g, s1, s2);
    if (cift_yonlu) {
        silindi |= tek_yonlu_kenar_sil(g, s2, s1);
    }
    return silindi;
}

void graf_yazdir(const SehirGrafi *g) {
    SehirDugumu *s;

    if (g == NULL || g->sehir_sayisi == 0) {
        printf("[BILGI] Dagitim aginda kayitli sehir bulunmamaktadir.\n");
        return;
    }

    printf("\n=== DAGITIM AGI GRAFI (Sehir: %zu, Baglanti: %zu) ===\n",
           g->sehir_sayisi, g->kenar_sayisi);
    s = g->sehir_basi;
    while (s != NULL) {
        Kenar *k = s->komsu_basi;
        printf("  %-14s -> ", s->ad);
        if (k == NULL) {
            printf("(Baglanti yok)");
        }
        while (k != NULL) {
            printf("%s (%.0f km)", k->hedef->ad, k->mesafe_km);
            if (k->sonraki != NULL) {
                printf(", ");
            }
            k = k->sonraki;
        }
        printf("\n");
        s = s->sonraki;
    }
}

const IRaporlanabilir *graf_rapor_arayuzu(const SehirGrafi *g) {
    if (g == NULL) {
        return NULL;
    }
    return &g->rapor_arayuzu;
}

void graf_yok_et(SehirGrafi *g) {
    SehirDugumu *s;

    if (g == NULL) {
        return;
    }

    s = g->sehir_basi;
    while (s != NULL) {
        SehirDugumu *sonraki_s = s->sonraki;
        Kenar *k = s->komsu_basi;
        while (k != NULL) {
            Kenar *sonraki_k = k->sonraki;
            free(k);
            k = sonraki_k;
        }
        free(s);
        s = sonraki_s;
    }
    free(g);
}

/* =========================================================================
 * Yardimci Graf Indeksleme ve Min-Heap / Union-Find Yapilari
 * ========================================================================= */

static size_t sehir_indeksi_bul(SehirDugumu *const *dugumler, size_t n, const SehirDugumu *hedef) {
    size_t i;
    for (i = 0; i < n; i++) {
        if (dugumler[i] == hedef) {
            return i;
        }
    }
    return n;
}

static SehirDugumu **graf_dugum_dizisi_olustur(const SehirGrafi *g) {
    SehirDugumu **dugumler;
    SehirDugumu *s;
    size_t i = 0;

    if (g == NULL || g->sehir_sayisi == 0) {
        return NULL;
    }

    dugumler = (SehirDugumu **)malloc(g->sehir_sayisi * sizeof(SehirDugumu *));
    if (dugumler == NULL) {
        return NULL;
    }

    s = g->sehir_basi;
    while (s != NULL && i < g->sehir_sayisi) {
        dugumler[i++] = s;
        s = s->sonraki;
    }
    return dugumler;
}

typedef struct DijkstraDugum {
    size_t sehir_idx;
    double mesafe;
} DijkstraDugum;

typedef struct DijkstraHeap {
    DijkstraDugum *dizi;
    size_t boyut;
    size_t kapasite;
} DijkstraHeap;

static int d_heap_ekle(DijkstraHeap *h, size_t idx, double mesafe) {
    size_t i;
    if (h->boyut >= h->kapasite) {
        size_t yeni_kap = h->kapasite == 0 ? 16 : h->kapasite * 2;
        DijkstraDugum *yeni = (DijkstraDugum *)realloc(h->dizi, yeni_kap * sizeof(DijkstraDugum));
        if (yeni == NULL) {
            return 0;
        }
        h->dizi = yeni;
        h->kapasite = yeni_kap;
    }
    i = h->boyut++;
    h->dizi[i].sehir_idx = idx;
    h->dizi[i].mesafe = mesafe;
    while (i > 0) {
        size_t ebeveyn = (i - 1) / 2;
        if (h->dizi[i].mesafe < h->dizi[ebeveyn].mesafe) {
            DijkstraDugum tmp = h->dizi[i];
            h->dizi[i] = h->dizi[ebeveyn];
            h->dizi[ebeveyn] = tmp;
            i = ebeveyn;
        } else {
            break;
        }
    }
    return 1;
}

static DijkstraDugum d_heap_cikar(DijkstraHeap *h) {
    DijkstraDugum kok = h->dizi[0];
    size_t i = 0;
    h->boyut--;
    if (h->boyut > 0) {
        h->dizi[0] = h->dizi[h->boyut];
        for (;;) {
            size_t sol = 2 * i + 1;
            size_t sag = 2 * i + 2;
            size_t en_kucuk = i;
            if (sol < h->boyut && h->dizi[sol].mesafe < h->dizi[en_kucuk].mesafe) {
                en_kucuk = sol;
            }
            if (sag < h->boyut && h->dizi[sag].mesafe < h->dizi[en_kucuk].mesafe) {
                en_kucuk = sag;
            }
            if (en_kucuk != i) {
                DijkstraDugum tmp = h->dizi[i];
                h->dizi[i] = h->dizi[en_kucuk];
                h->dizi[en_kucuk] = tmp;
                i = en_kucuk;
            } else {
                break;
            }
        }
    }
    return kok;
}

/* =========================================================================
 * Dijkstra En Kisa Yol Algoritmasi: O((V + E) log V)
 * ========================================================================= */

void graf_rota_sonucu_temizle(RotaSonucu *sonuc) {
    if (sonuc == NULL) {
        return;
    }
    free(sonuc->yol_sehirleri);
    sonuc->yol_sehirleri = NULL;
    sonuc->bulundu = 0;
    sonuc->toplam_mesafe_km = 0.0;
    sonuc->adim_sayisi = 0;
}

int graf_dijkstra_en_kisa_yol(const SehirGrafi *g, const char *baslangic,
                              const char *varis, RotaSonucu *sonuc) {
    SehirDugumu **dugumler = NULL;
    SehirDugumu *s_bas;
    SehirDugumu *s_var;
    size_t n;
    size_t bas_idx;
    size_t var_idx;
    double *mesafe = NULL;
    size_t *onceki = NULL;
    int *ziyaret = NULL;
    DijkstraHeap heap;
    size_t i;

    if (sonuc == NULL) {
        return 0;
    }
    sonuc->bulundu = 0;
    sonuc->toplam_mesafe_km = 0.0;
    sonuc->adim_sayisi = 0;
    sonuc->yol_sehirleri = NULL;

    if (g == NULL || baslangic == NULL || varis == NULL || g->sehir_sayisi == 0) {
        return 0;
    }

    s_bas = graf_sehir_ara(g, baslangic);
    s_var = graf_sehir_ara(g, varis);
    if (s_bas == NULL || s_var == NULL) {
        return 0;
    }

    if (s_bas == s_var) {
        sonuc->yol_sehirleri = (SehirDugumu **)malloc(sizeof(SehirDugumu *));
        if (sonuc->yol_sehirleri == NULL) {
            return 0;
        }
        sonuc->yol_sehirleri[0] = s_bas;
        sonuc->bulundu = 1;
        sonuc->toplam_mesafe_km = 0.0;
        sonuc->adim_sayisi = 1;
        return 1;
    }

    n = g->sehir_sayisi;
    dugumler = graf_dugum_dizisi_olustur(g);
    mesafe = (double *)malloc(n * sizeof(double));
    onceki = (size_t *)malloc(n * sizeof(size_t));
    ziyaret = (int *)calloc(n, sizeof(int));
    heap.dizi = NULL;
    heap.boyut = 0;
    heap.kapasite = 0;

    if (dugumler == NULL || mesafe == NULL || onceki == NULL || ziyaret == NULL) {
        free(dugumler);
        free(mesafe);
        free(onceki);
        free(ziyaret);
        return 0;
    }

    for (i = 0; i < n; i++) {
        mesafe[i] = DBL_MAX;
        onceki[i] = n;
    }

    bas_idx = sehir_indeksi_bul(dugumler, n, s_bas);
    var_idx = sehir_indeksi_bul(dugumler, n, s_var);
    mesafe[bas_idx] = 0.0;
    d_heap_ekle(&heap, bas_idx, 0.0);

    while (heap.boyut > 0) {
        DijkstraDugum en_yakin = d_heap_cikar(&heap);
        size_t u = en_yakin.sehir_idx;
        Kenar *k;

        if (ziyaret[u]) {
            continue;
        }
        ziyaret[u] = 1;
        if (u == var_idx) {
            break;
        }

        k = dugumler[u]->komsu_basi;
        while (k != NULL) {
            size_t v = sehir_indeksi_bul(dugumler, n, k->hedef);
            if (v < n && !ziyaret[v]) {
                double yeni_mesafe = mesafe[u] + k->mesafe_km;
                if (yeni_mesafe < mesafe[v]) {
                    mesafe[v] = yeni_mesafe;
                    onceki[v] = u;
                    d_heap_ekle(&heap, v, yeni_mesafe);
                }
            }
            k = k->sonraki;
        }
    }

    if (mesafe[var_idx] < DBL_MAX) {
        size_t adim = 0;
        size_t cur = var_idx;
        while (cur < n) {
            adim++;
            if (cur == bas_idx) {
                break;
            }
            cur = onceki[cur];
        }

        sonuc->yol_sehirleri = (SehirDugumu **)malloc(adim * sizeof(SehirDugumu *));
        if (sonuc->yol_sehirleri != NULL) {
            size_t pos = adim;
            cur = var_idx;
            while (pos > 0 && cur < n) {
                sonuc->yol_sehirleri[--pos] = dugumler[cur];
                if (cur == bas_idx) {
                    break;
                }
                cur = onceki[cur];
            }
            sonuc->bulundu = 1;
            sonuc->toplam_mesafe_km = mesafe[var_idx];
            sonuc->adim_sayisi = adim;
        }
    }

    free(heap.dizi);
    free(ziyaret);
    free(onceki);
    free(mesafe);
    free(dugumler);
    return sonuc->bulundu;
}

void graf_dijkstra_yazdir(const SehirGrafi *g, const char *baslangic, const char *varis) {
    RotaSonucu sonuc;
    size_t i;

    if (!graf_dijkstra_en_kisa_yol(g, baslangic, varis, &sonuc)) {
        printf("[BILGI] '%s' -> '%s' arasinda gecerli bir rota bulunamadi.\n",
               baslangic != NULL ? baslangic : "?",
               varis != NULL ? varis : "?");
        graf_rota_sonucu_temizle(&sonuc);
        return;
    }

    printf("\n=== DIJKSTRA EN KISA ROTA (%s -> %s) ===\n", baslangic, varis);
    printf("  Toplam Mesafe : %.1f km | Durak Sayisi: %zu\n",
           sonuc.toplam_mesafe_km, sonuc.adim_sayisi);
    printf("  Optimum Rota  : ");
    for (i = 0; i < sonuc.adim_sayisi; i++) {
        printf("%s", sonuc.yol_sehirleri[i]->ad);
        if (i + 1 < sonuc.adim_sayisi) {
            Kenar *ara = graf_rota_ara(g, sonuc.yol_sehirleri[i]->ad,
                                       sonuc.yol_sehirleri[i + 1]->ad);
            printf(" ==(%.0f km)==> ", ara != NULL ? ara->mesafe_km : 0.0);
        }
    }
    printf("\n");
    graf_rota_sonucu_temizle(&sonuc);
}

/* =========================================================================
 * Minimum Kapsayan Agac (MST): Kruskal (Union-Find) ve Prim
 * ========================================================================= */

typedef struct KruskalKenar {
    size_t u;
    size_t v;
    double mesafe;
} KruskalKenar;

static void kruskal_kenar_sirala(KruskalKenar *dizi, size_t sol, size_t sag) {
    while (sol < sag) {
        size_t i = sol;
        size_t j = sag;
        double pivot = dizi[sol + (sag - sol) / 2].mesafe;

        while (i <= j) {
            while (dizi[i].mesafe < pivot) i++;
            while (dizi[j].mesafe > pivot) {
                if (j == 0) break;
                j--;
            }
            if (i <= j) {
                KruskalKenar tmp = dizi[i];
                dizi[i] = dizi[j];
                dizi[j] = tmp;
                i++;
                if (j == 0) break;
                j--;
            }
        }
        if (i <= sag && j > sol) {
            if ((sag - i) > (j - sol)) {
                kruskal_kenar_sirala(dizi, sol, j);
                sol = i;
            } else {
                kruskal_kenar_sirala(dizi, i, sag);
                sag = j;
            }
        } else if (i <= sag) {
            sol = i;
        } else if (j > sol) {
            sag = j;
        } else {
            break;
        }
    }
}

static size_t uf_bul(size_t *ebeveyn, size_t x) {
    while (ebeveyn[x] != x) {
        ebeveyn[x] = ebeveyn[ebeveyn[x]];
        x = ebeveyn[x];
    }
    return x;
}

static void uf_birlestir(size_t *ebeveyn, size_t *derece, size_t a, size_t b) {
    size_t kok_a = uf_bul(ebeveyn, a);
    size_t kok_b = uf_bul(ebeveyn, b);
    if (kok_a == kok_b) {
        return;
    }
    if (derece[kok_a] < derece[kok_b]) {
        ebeveyn[kok_a] = kok_b;
    } else if (derece[kok_a] > derece[kok_b]) {
        ebeveyn[kok_b] = kok_a;
    } else {
        ebeveyn[kok_b] = kok_a;
        derece[kok_a]++;
    }
}

void graf_mst_sonucu_temizle(MstSonucu *sonuc) {
    if (sonuc == NULL) {
        return;
    }
    free(sonuc->kenarlar);
    sonuc->kenarlar = NULL;
    sonuc->kenar_sayisi = 0;
    sonuc->toplam_mesafe_km = 0.0;
    sonuc->tum_ag_bagli_mi = 0;
}

int graf_mst_kruskal(const SehirGrafi *g, MstSonucu *sonuc) {
    SehirDugumu **dugumler = NULL;
    KruskalKenar *tum_kenarlar = NULL;
    size_t *ebeveyn = NULL;
    size_t *derece = NULL;
    size_t n;
    size_t max_k;
    size_t k_say = 0;
    size_t i;

    if (sonuc == NULL) {
        return 0;
    }
    sonuc->kenar_sayisi = 0;
    sonuc->toplam_mesafe_km = 0.0;
    sonuc->tum_ag_bagli_mi = 0;
    sonuc->kenarlar = NULL;

    if (g == NULL || g->sehir_sayisi == 0) {
        return 0;
    }

    n = g->sehir_sayisi;
    if (n == 1) {
        sonuc->tum_ag_bagli_mi = 1;
        return 1;
    }

    dugumler = graf_dugum_dizisi_olustur(g);
    max_k = g->kenar_sayisi > 0 ? g->kenar_sayisi : 1;
    tum_kenarlar = (KruskalKenar *)malloc(max_k * sizeof(KruskalKenar));
    ebeveyn = (size_t *)malloc(n * sizeof(size_t));
    derece = (size_t *)calloc(n, sizeof(size_t));
    sonuc->kenarlar = (MstKenarBilgisi *)malloc((n - 1) * sizeof(MstKenarBilgisi));

    if (dugumler == NULL || tum_kenarlar == NULL || ebeveyn == NULL ||
        derece == NULL || sonuc->kenarlar == NULL) {
        free(dugumler);
        free(tum_kenarlar);
        free(ebeveyn);
        free(derece);
        graf_mst_sonucu_temizle(sonuc);
        return 0;
    }

    for (i = 0; i < n; i++) {
        Kenar *k = dugumler[i]->komsu_basi;
        ebeveyn[i] = i;
        while (k != NULL) {
            size_t j = sehir_indeksi_bul(dugumler, n, k->hedef);
            if (j < n && k_say < max_k &&
                (i < j || graf_rota_ara(g, dugumler[j]->ad, dugumler[i]->ad) == NULL)) {
                tum_kenarlar[k_say].u = i;
                tum_kenarlar[k_say].v = j;
                tum_kenarlar[k_say].mesafe = k->mesafe_km;
                k_say++;
            }
            k = k->sonraki;
        }
    }

    if (k_say > 1) {
        kruskal_kenar_sirala(tum_kenarlar, 0, k_say - 1);
    }

    for (i = 0; i < k_say && sonuc->kenar_sayisi < n - 1; i++) {
        size_t u = tum_kenarlar[i].u;
        size_t v = tum_kenarlar[i].v;
        if (uf_bul(ebeveyn, u) != uf_bul(ebeveyn, v)) {
            MstKenarBilgisi *cikti = &sonuc->kenarlar[sonuc->kenar_sayisi++];
            guvenli_strncpy(cikti->kaynak, dugumler[u]->ad, sizeof(cikti->kaynak));
            guvenli_strncpy(cikti->hedef, dugumler[v]->ad, sizeof(cikti->hedef));
            cikti->mesafe_km = tum_kenarlar[i].mesafe;
            sonuc->toplam_mesafe_km += tum_kenarlar[i].mesafe;
            uf_birlestir(ebeveyn, derece, u, v);
        }
    }

    sonuc->tum_ag_bagli_mi = (sonuc->kenar_sayisi == n - 1) ? 1 : 0;

    free(derece);
    free(ebeveyn);
    free(tum_kenarlar);
    free(dugumler);
    return 1;
}

int graf_mst_prim(const SehirGrafi *g, const char *baslangic_ad, MstSonucu *sonuc) {
    SehirDugumu **dugumler = NULL;
    double *min_agirlik = NULL;
    size_t *ebeveyn = NULL;
    int *agacta = NULL;
    size_t n;
    size_t bas_idx = 0;
    size_t adim;
    size_t i;

    if (sonuc == NULL) {
        return 0;
    }
    sonuc->kenar_sayisi = 0;
    sonuc->toplam_mesafe_km = 0.0;
    sonuc->tum_ag_bagli_mi = 0;
    sonuc->kenarlar = NULL;

    if (g == NULL || g->sehir_sayisi == 0) {
        return 0;
    }

    n = g->sehir_sayisi;
    if (n == 1) {
        sonuc->tum_ag_bagli_mi = 1;
        return 1;
    }

    dugumler = graf_dugum_dizisi_olustur(g);
    min_agirlik = (double *)malloc(n * sizeof(double));
    ebeveyn = (size_t *)malloc(n * sizeof(size_t));
    agacta = (int *)calloc(n, sizeof(int));
    sonuc->kenarlar = (MstKenarBilgisi *)malloc((n - 1) * sizeof(MstKenarBilgisi));

    if (dugumler == NULL || min_agirlik == NULL || ebeveyn == NULL ||
        agacta == NULL || sonuc->kenarlar == NULL) {
        free(dugumler);
        free(min_agirlik);
        free(ebeveyn);
        free(agacta);
        graf_mst_sonucu_temizle(sonuc);
        return 0;
    }

    if (baslangic_ad != NULL && baslangic_ad[0] != '\0') {
        SehirDugumu *bas_s = graf_sehir_ara(g, baslangic_ad);
        if (bas_s == NULL) {
            free(dugumler);
            free(min_agirlik);
            free(ebeveyn);
            free(agacta);
            graf_mst_sonucu_temizle(sonuc);
            return 0;
        }
        bas_idx = sehir_indeksi_bul(dugumler, n, bas_s);
    }

    for (i = 0; i < n; i++) {
        min_agirlik[i] = DBL_MAX;
        ebeveyn[i] = n;
    }
    min_agirlik[bas_idx] = 0.0;

    for (adim = 0; adim < n; adim++) {
        size_t u = n;
        double en_az = DBL_MAX;
        Kenar *k;

        for (i = 0; i < n; i++) {
            if (!agacta[i] && min_agirlik[i] < en_az) {
                en_az = min_agirlik[i];
                u = i;
            }
        }
        if (u == n) {
            break;
        }
        agacta[u] = 1;

        if (ebeveyn[u] < n && sonuc->kenar_sayisi < n - 1) {
            MstKenarBilgisi *cikti = &sonuc->kenarlar[sonuc->kenar_sayisi++];
            guvenli_strncpy(cikti->kaynak, dugumler[ebeveyn[u]]->ad, sizeof(cikti->kaynak));
            guvenli_strncpy(cikti->hedef, dugumler[u]->ad, sizeof(cikti->hedef));
            cikti->mesafe_km = min_agirlik[u];
            sonuc->toplam_mesafe_km += min_agirlik[u];
        }

        k = dugumler[u]->komsu_basi;
        while (k != NULL) {
            size_t v = sehir_indeksi_bul(dugumler, n, k->hedef);
            if (v < n && !agacta[v] && k->mesafe_km < min_agirlik[v]) {
                min_agirlik[v] = k->mesafe_km;
                ebeveyn[v] = u;
            }
            k = k->sonraki;
        }
    }

    sonuc->tum_ag_bagli_mi = (sonuc->kenar_sayisi == n - 1) ? 1 : 0;

    free(agacta);
    free(ebeveyn);
    free(min_agirlik);
    free(dugumler);
    return 1;
}

void graf_mst_sonucu_yazdir(const MstSonucu *sonuc, const char *algoritma_adi) {
    size_t i;
    if (sonuc == NULL) {
        return;
    }
    printf("\n=== MINIMUM KAPSAYAN AGAC (MST - %s) ===\n",
           algoritma_adi != NULL ? algoritma_adi : "MST");
    printf("  Secilen Kenar: %zu | Toplam Omurga Uzunlugu: %.1f km | Ag Bagli mi: %s\n",
           sonuc->kenar_sayisi,
           sonuc->toplam_mesafe_km,
           sonuc->tum_ag_bagli_mi ? "Evet (Tum sehirler bagli)" : "Hayir (Bilesenler ayrilmis)");
    for (i = 0; i < sonuc->kenar_sayisi; i++) {
        printf("  %2zu. %-14s <---> %-14s (%.1f km)\n",
               i + 1,
               sonuc->kenarlar[i].kaynak,
               sonuc->kenarlar[i].hedef,
               sonuc->kenarlar[i].mesafe_km);
    }
}

/* =========================================================================
 * Graf Dolasma: BFS (Genislik Oncelikli) ve DFS (Derinlik Oncelikli)
 * ========================================================================= */

/* Sehir dugumlerini diziye toplar (BFS / DFS indeks tabanli ziyaret isaretlemesi icin) */
static SehirDugumu **sehirleri_diziye_al(const SehirGrafi *g, size_t *adet) {
    SehirDugumu **dizi;
    SehirDugumu *s;
    size_t i = 0;

    *adet = 0;
    if (g == NULL || g->sehir_sayisi == 0) {
        return NULL;
    }
    dizi = (SehirDugumu **)malloc(g->sehir_sayisi * sizeof(SehirDugumu *));
    if (dizi == NULL) {
        return NULL;
    }
    for (s = g->sehir_basi; s != NULL && i < g->sehir_sayisi; s = s->sonraki) {
        dizi[i++] = s;
    }
    *adet = i;
    return dizi;
}

static void dolasim_sonucu_sifirla(DolasimSonucu *sonuc) {
    sonuc->sayi = 0;
    sonuc->sehirler = NULL;
    sonuc->seviye = NULL;
}

/* BFS: dairesel kuyruk gerektirmeyen indeks dizisi kuyrugu (her sehir en fazla 1 kez girer) */
int graf_bfs(const SehirGrafi *g, const char *baslangic, DolasimSonucu *sonuc) {
    SehirDugumu **sehirler;
    SehirDugumu *bas;
    size_t n;
    size_t on = 0;
    size_t arka = 0;
    size_t *kuyruk;
    int *mesafe;
    char *ziyaret;
    size_t bas_idx;

    if (sonuc == NULL) {
        return 0;
    }
    dolasim_sonucu_sifirla(sonuc);

    bas = graf_sehir_ara(g, baslangic);
    if (bas == NULL) {
        return 0;
    }
    sehirler = sehirleri_diziye_al(g, &n);
    if (sehirler == NULL) {
        return 0;
    }

    kuyruk = (size_t *)malloc(n * sizeof(size_t));
    mesafe = (int *)calloc(n, sizeof(int));
    ziyaret = (char *)calloc(n, sizeof(char));
    sonuc->sehirler = (SehirDugumu **)malloc(n * sizeof(SehirDugumu *));
    sonuc->seviye = (int *)malloc(n * sizeof(int));
    if (kuyruk == NULL || mesafe == NULL || ziyaret == NULL ||
        sonuc->sehirler == NULL || sonuc->seviye == NULL) {
        free(kuyruk);
        free(mesafe);
        free(ziyaret);
        free(sehirler);
        graf_dolasim_temizle(sonuc);
        return 0;
    }

    bas_idx = sehir_indeksi_bul(sehirler, n, bas);
    kuyruk[arka++] = bas_idx;
    ziyaret[bas_idx] = 1;

    while (on < arka) {
        size_t u = kuyruk[on++];
        const Kenar *k;

        sonuc->sehirler[sonuc->sayi] = sehirler[u];
        sonuc->seviye[sonuc->sayi] = mesafe[u];
        sonuc->sayi++;

        for (k = sehirler[u]->komsu_basi; k != NULL; k = k->sonraki) {
            size_t v = sehir_indeksi_bul(sehirler, n, k->hedef);
            if (v < n && !ziyaret[v]) {
                ziyaret[v] = 1;
                mesafe[v] = mesafe[u] + 1;
                kuyruk[arka++] = v;
            }
        }
    }

    free(kuyruk);
    free(mesafe);
    free(ziyaret);
    free(sehirler);
    return 1;
}

/* DFS: ozyineleme yerine acik (explicit) yigit dizisi kullanir; en fazla kenar_sayisi + 1 itme yapilir. */
int graf_dfs(const SehirGrafi *g, const char *baslangic, DolasimSonucu *sonuc) {
    SehirDugumu **sehirler;
    SehirDugumu *bas;
    size_t n;
    size_t tepe = 0;
    size_t yigit_kapasite;
    size_t *yigit;
    int *yigit_derinlik;
    char *ziyaret;

    if (sonuc == NULL) {
        return 0;
    }
    dolasim_sonucu_sifirla(sonuc);

    bas = graf_sehir_ara(g, baslangic);
    if (bas == NULL) {
        return 0;
    }
    sehirler = sehirleri_diziye_al(g, &n);
    if (sehirler == NULL) {
        return 0;
    }

    yigit_kapasite = g->kenar_sayisi + 2;
    yigit = (size_t *)malloc(yigit_kapasite * sizeof(size_t));
    yigit_derinlik = (int *)malloc(yigit_kapasite * sizeof(int));
    ziyaret = (char *)calloc(n, sizeof(char));
    sonuc->sehirler = (SehirDugumu **)malloc(n * sizeof(SehirDugumu *));
    sonuc->seviye = (int *)malloc(n * sizeof(int));
    if (yigit == NULL || yigit_derinlik == NULL || ziyaret == NULL ||
        sonuc->sehirler == NULL || sonuc->seviye == NULL) {
        free(yigit);
        free(yigit_derinlik);
        free(ziyaret);
        free(sehirler);
        graf_dolasim_temizle(sonuc);
        return 0;
    }

    yigit[tepe] = sehir_indeksi_bul(sehirler, n, bas);
    yigit_derinlik[tepe] = 0;
    tepe++;

    while (tepe > 0) {
        size_t u;
        int derinlik;
        const Kenar *k;

        tepe--;
        u = yigit[tepe];
        derinlik = yigit_derinlik[tepe];
        if (ziyaret[u]) {
            continue;
        }
        ziyaret[u] = 1;
        sonuc->sehirler[sonuc->sayi] = sehirler[u];
        sonuc->seviye[sonuc->sayi] = derinlik;
        sonuc->sayi++;

        for (k = sehirler[u]->komsu_basi; k != NULL; k = k->sonraki) {
            size_t v = sehir_indeksi_bul(sehirler, n, k->hedef);
            if (v < n && !ziyaret[v] && tepe < yigit_kapasite) {
                yigit[tepe] = v;
                yigit_derinlik[tepe] = derinlik + 1;
                tepe++;
            }
        }
    }

    free(yigit);
    free(yigit_derinlik);
    free(ziyaret);
    free(sehirler);
    return 1;
}

void graf_dolasim_yazdir(const DolasimSonucu *sonuc, const char *algoritma_adi, const char *baslangic) {
    size_t i;
    int bfs_mi;

    if (sonuc == NULL || sonuc->sayi == 0) {
        printf("[BILGI] Dolasim sonucu bos (baslangic sehri bulunamadi).\n");
        return;
    }
    bfs_mi = (algoritma_adi != NULL && algoritma_adi[0] == 'B');
    printf("\n=== GRAF DOLASMA (%s) | Baslangic: %s | Erisilen Sehir: %zu ===\n",
           algoritma_adi != NULL ? algoritma_adi : "Dolasma",
           baslangic != NULL ? baslangic : "-", sonuc->sayi);
    for (i = 0; i < sonuc->sayi; i++) {
        printf("  %2zu. %-14s (%s: %d)\n", i + 1, sonuc->sehirler[i]->ad,
               bfs_mi ? "Aktarma" : "Derinlik", sonuc->seviye[i]);
    }
}

void graf_dolasim_temizle(DolasimSonucu *sonuc) {
    if (sonuc == NULL) {
        return;
    }
    free(sonuc->sehirler);
    free(sonuc->seviye);
    sonuc->sehirler = NULL;
    sonuc->seviye = NULL;
    sonuc->sayi = 0;
}
