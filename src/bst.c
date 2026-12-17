#include "bst.h"

#include <stdio.h>
#include <stdlib.h>

/* Bilesik anahtar karsilastirma: once agirlik, esitse takip no (buyuk/kucuk harf duyarsiz) */
static int anahtar_karsilastir(double ag_a, const char *tn_a, double ag_b, const char *tn_b) {
    const char *a = tn_a;
    const char *b = tn_b;

    if (ag_a < ag_b) return -1;
    if (ag_a > ag_b) return 1;

    while (*a != '\0' && *b != '\0') {
        char ca = *a;
        char cb = *b;
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) {
            return (ca < cb) ? -1 : 1;
        }
        a++;
        b++;
    }
    if (*a == '\0' && *b == '\0') return 0;
    return (*a == '\0') ? -1 : 1;
}

static int kargo_anahtar_karsilastir(const Kargo *a, const Kargo *b) {
    return anahtar_karsilastir(a->agirlik_kg, a->takip_no, b->agirlik_kg, b->takip_no);
}

Bst *bst_olustur(void) {
    Bst *t = (Bst *)malloc(sizeof(Bst));
    if (t == NULL) {
        return NULL;
    }
    t->kok = NULL;
    t->dugum_sayisi = 0;
    return t;
}

/* Ekleme: dongu ile iner (ozyineleme yok), ayni anahtar tekrar eklenmez. */
int bst_ekle(Bst *t, Kargo *kargo) {
    BstDugum *yeni;
    BstDugum *ebeveyn = NULL;
    BstDugum *gecici;
    int yon = 0;

    if (t == NULL || kargo == NULL) {
        return 0;
    }

    gecici = t->kok;
    while (gecici != NULL) {
        yon = kargo_anahtar_karsilastir(kargo, gecici->veri);
        if (yon == 0) {
            return 0;
        }
        ebeveyn = gecici;
        gecici = (yon < 0) ? gecici->sol : gecici->sag;
    }

    yeni = (BstDugum *)malloc(sizeof(BstDugum));
    if (yeni == NULL) {
        return 0;
    }
    yeni->veri = kargo;
    yeni->sol = NULL;
    yeni->sag = NULL;

    if (ebeveyn == NULL) {
        t->kok = yeni;
    } else if (yon < 0) {
        ebeveyn->sol = yeni;
    } else {
        ebeveyn->sag = yeni;
    }
    t->dugum_sayisi++;
    return 1;
}

Kargo *bst_ara(const Bst *t, double agirlik_kg, const char *takip_no) {
    const BstDugum *g;

    if (t == NULL || takip_no == NULL) {
        return NULL;
    }
    g = t->kok;
    while (g != NULL) {
        int c = anahtar_karsilastir(agirlik_kg, takip_no, g->veri->agirlik_kg, g->veri->takip_no);
        if (c == 0) {
            return g->veri;
        }
        g = (c < 0) ? g->sol : g->sag;
    }
    return NULL;
}

static BstDugum *alt_agac_min(BstDugum *d) {
    while (d != NULL && d->sol != NULL) {
        d = d->sol;
    }
    return d;
}

/* Silme (3 durum): yaprak / tek cocuk / iki cocuk (sag alt agacin en kucugu = inorder ardil) */
static BstDugum *sil_ozyinele(BstDugum *d, const Kargo *kargo, int *silindi) {
    int c;

    if (d == NULL) {
        return NULL;
    }
    c = kargo_anahtar_karsilastir(kargo, d->veri);
    if (c < 0) {
        d->sol = sil_ozyinele(d->sol, kargo, silindi);
        return d;
    }
    if (c > 0) {
        d->sag = sil_ozyinele(d->sag, kargo, silindi);
        return d;
    }

    *silindi = 1;
    if (d->sol == NULL && d->sag == NULL) {          /* Durum 1: yaprak */
        free(d);
        return NULL;
    }
    if (d->sol == NULL) {                            /* Durum 2a: yalniz sag cocuk */
        BstDugum *sag = d->sag;
        free(d);
        return sag;
    }
    if (d->sag == NULL) {                            /* Durum 2b: yalniz sol cocuk */
        BstDugum *sol = d->sol;
        free(d);
        return sol;
    }
    {                                                /* Durum 3: iki cocuk */
        BstDugum *ardil = alt_agac_min(d->sag);
        int ic_silindi = 0;
        Kargo *ardil_veri = ardil->veri;
        d->veri = ardil_veri;
        d->sag = sil_ozyinele(d->sag, ardil_veri, &ic_silindi);
        return d;
    }
}

int bst_sil(Bst *t, const Kargo *kargo) {
    int silindi = 0;

    if (t == NULL || kargo == NULL) {
        return 0;
    }
    t->kok = sil_ozyinele(t->kok, kargo, &silindi);
    if (silindi) {
        t->dugum_sayisi--;
    }
    return silindi;
}

Kargo *bst_min(const Bst *t) {
    BstDugum *g;
    if (t == NULL || t->kok == NULL) {
        return NULL;
    }
    g = alt_agac_min(t->kok);
    return g->veri;
}

Kargo *bst_max(const Bst *t) {
    BstDugum *g;
    if (t == NULL || t->kok == NULL) {
        return NULL;
    }
    g = t->kok;
    while (g->sag != NULL) {
        g = g->sag;
    }
    return g->veri;
}

static size_t yukseklik_ozyinele(const BstDugum *d) {
    size_t sol;
    size_t sag;
    if (d == NULL) {
        return 0;
    }
    sol = yukseklik_ozyinele(d->sol);
    sag = yukseklik_ozyinele(d->sag);
    return 1 + (sol > sag ? sol : sag);
}

size_t bst_yukseklik(const Bst *t) {
    return (t == NULL) ? 0 : yukseklik_ozyinele(t->kok);
}

static void inorder_oz(const BstDugum *d, BstZiyaretci z, void *b) {
    if (d == NULL) return;
    inorder_oz(d->sol, z, b);
    z(d->veri, b);
    inorder_oz(d->sag, z, b);
}

static void preorder_oz(const BstDugum *d, BstZiyaretci z, void *b) {
    if (d == NULL) return;
    z(d->veri, b);
    preorder_oz(d->sol, z, b);
    preorder_oz(d->sag, z, b);
}

static void postorder_oz(const BstDugum *d, BstZiyaretci z, void *b) {
    if (d == NULL) return;
    postorder_oz(d->sol, z, b);
    postorder_oz(d->sag, z, b);
    z(d->veri, b);
}

void bst_inorder(const Bst *t, BstZiyaretci ziyaretci, void *baglam) {
    if (t != NULL && ziyaretci != NULL) inorder_oz(t->kok, ziyaretci, baglam);
}

void bst_preorder(const Bst *t, BstZiyaretci ziyaretci, void *baglam) {
    if (t != NULL && ziyaretci != NULL) preorder_oz(t->kok, ziyaretci, baglam);
}

void bst_postorder(const Bst *t, BstZiyaretci ziyaretci, void *baglam) {
    if (t != NULL && ziyaretci != NULL) postorder_oz(t->kok, ziyaretci, baglam);
}

typedef struct AralikBaglam {
    double min_kg;
    double max_kg;
    Kargo **sonuclar;
    size_t max_sonuc;
    size_t toplam;
} AralikBaglam;

/* Aralik disindaki alt agaclar budanir: O(h + k) */
static void aralik_ozyinele(const BstDugum *d, AralikBaglam *b) {
    if (d == NULL) {
        return;
    }
    if (d->veri->agirlik_kg >= b->min_kg) {
        aralik_ozyinele(d->sol, b);
    }
    if (d->veri->agirlik_kg >= b->min_kg && d->veri->agirlik_kg <= b->max_kg) {
        if (b->sonuclar != NULL && b->toplam < b->max_sonuc) {
            b->sonuclar[b->toplam] = d->veri;
        }
        b->toplam++;
    }
    if (d->veri->agirlik_kg <= b->max_kg) {
        aralik_ozyinele(d->sag, b);
    }
}

size_t bst_aralik_sorgu(const Bst *t, double min_kg, double max_kg, Kargo **sonuclar, size_t max_sonuc) {
    AralikBaglam b;
    if (t == NULL || min_kg > max_kg) {
        return 0;
    }
    b.min_kg = min_kg;
    b.max_kg = max_kg;
    b.sonuclar = sonuclar;
    b.max_sonuc = max_sonuc;
    b.toplam = 0;
    aralik_ozyinele(t->kok, &b);
    return b.toplam;
}

static void gorsel_ozyinele(const BstDugum *d, const char *onek, int son_mu, const char *etiket,
                            size_t derinlik, size_t max_derinlik, size_t *satir, size_t max_satir) {
    char yeni_onek[160];
    const BstDugum *cocuklar[2];
    size_t i;

    if (d == NULL || *satir >= max_satir) {
        return;
    }
    printf("%s%s%s %.1f kg [%s]\n", onek, (derinlik == 0) ? "" : (son_mu ? "`-- " : "|-- "),
           etiket, d->veri->agirlik_kg, d->veri->takip_no);
    (*satir)++;
    if (derinlik + 1 >= max_derinlik) {
        return;
    }

    snprintf(yeni_onek, sizeof(yeni_onek), "%s%s", onek, (derinlik == 0) ? "" : (son_mu ? "    " : "|   "));
    cocuklar[0] = d->sol;
    cocuklar[1] = d->sag;
    for (i = 0; i < 2; i++) {
        if (cocuklar[i] != NULL) {
            int son = (i == 1) || (cocuklar[1] == NULL);
            gorsel_ozyinele(cocuklar[i], yeni_onek, son, (i == 0) ? "[Sol]" : "[Sag]",
                            derinlik + 1, max_derinlik, satir, max_satir);
        }
    }
}

void bst_gorsellestir(const Bst *t, size_t max_derinlik, size_t max_satir) {
    size_t satir = 0;
    if (t == NULL || t->kok == NULL) {
        printf("[BILGI] BST bos.\n");
        return;
    }
    printf("=== AGIRLIK BST GORSELLESTIRME (Dugum: %zu | Yukseklik: %zu | Ilk %zu Seviye) ===\n",
           t->dugum_sayisi, bst_yukseklik(t), max_derinlik);
    gorsel_ozyinele(t->kok, "", 1, "[Kok]", 0, max_derinlik, &satir, max_satir);
}

static void yok_et_ozyinele(BstDugum *d) {
    if (d == NULL) {
        return;
    }
    yok_et_ozyinele(d->sol);
    yok_et_ozyinele(d->sag);
    free(d);
}

void bst_yok_et(Bst *t) {
    if (t == NULL) {
        return;
    }
    yok_et_ozyinele(t->kok);
    free(t);
}
