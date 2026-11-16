#include "graf.h"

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
        if (metin_esit_duyarsiz(gecici->ad, ad)) {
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
    if (metin_esit_duyarsiz(sehir1, sehir2)) {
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
