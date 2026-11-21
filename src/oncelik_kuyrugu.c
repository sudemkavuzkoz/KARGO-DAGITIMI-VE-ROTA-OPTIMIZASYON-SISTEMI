#include "oncelik_kuyrugu.h"

#include <stdio.h>
#include <stdlib.h>

static int tip_oncelik_puani(KargoTipi tip) {
    switch (tip) {
        case KARGO_TIP_EKSPRES:     return 0;
        case KARGO_TIP_KIRILABILIR: return 1;
        case KARGO_TIP_STANDART:    return 2;
        default:                    return 3;
    }
}

/* a, b'den daha yuksek oncelikli ise negatif deger dondurur (Min-Heap) */
static int oncelik_karsilastir(const Kargo *a, const Kargo *b) {
    int ta;
    int tb;

    if (a->oncelik != b->oncelik) {
        return (int)a->oncelik - (int)b->oncelik;
    }

    ta = tip_oncelik_puani(a->tip);
    tb = tip_oncelik_puani(b->tip);
    if (ta != tb) {
        return ta - tb;
    }

    if (a->kayit_sirasi < b->kayit_sirasi) return -1;
    if (a->kayit_sirasi > b->kayit_sirasi) return 1;
    return 0;
}

static void takas_kargo(Kargo **a, Kargo **b) {
    Kargo *gecici = *a;
    *a = *b;
    *b = gecici;
}

static void yukari_tasi(OncelikKuyrugu *pq, size_t indeks) {
    while (indeks > 0) {
        size_t ebeveyn = (indeks - 1) / 2;
        if (oncelik_karsilastir(pq->dizi[indeks], pq->dizi[ebeveyn]) < 0) {
            takas_kargo(&pq->dizi[indeks], &pq->dizi[ebeveyn]);
            indeks = ebeveyn;
        } else {
            break;
        }
    }
}

static void asagi_tasi(OncelikKuyrugu *pq, size_t indeks) {
    for (;;) {
        size_t sol = 2 * indeks + 1;
        size_t sag = 2 * indeks + 2;
        size_t en_iyi = indeks;

        if (sol < pq->boyut &&
            oncelik_karsilastir(pq->dizi[sol], pq->dizi[en_iyi]) < 0) {
            en_iyi = sol;
        }
        if (sag < pq->boyut &&
            oncelik_karsilastir(pq->dizi[sag], pq->dizi[en_iyi]) < 0) {
            en_iyi = sag;
        }

        if (en_iyi != indeks) {
            takas_kargo(&pq->dizi[indeks], &pq->dizi[en_iyi]);
            indeks = en_iyi;
        } else {
            break;
        }
    }
}

OncelikKuyrugu *heap_olustur(size_t baslangic_kapasite) {
    OncelikKuyrugu *pq;
    size_t kapasite = baslangic_kapasite < 16 ? 16 : baslangic_kapasite;

    pq = (OncelikKuyrugu *)malloc(sizeof(OncelikKuyrugu));
    if (pq == NULL) {
        return NULL;
    }

    pq->dizi = (Kargo **)malloc(kapasite * sizeof(Kargo *));
    if (pq->dizi == NULL) {
        free(pq);
        return NULL;
    }

    pq->boyut = 0;
    pq->kapasite = kapasite;
    return pq;
}

static int heap_ic_ekle(OncelikKuyrugu *pq, Kargo *kargo, int tekrari_kontrol_et) {
    if (pq == NULL || kargo == NULL) {
        return 0;
    }

    if (tekrari_kontrol_et && heap_ara(pq, kargo->takip_no) != NULL) {
        return 0;
    }

    if (pq->boyut >= pq->kapasite) {
        size_t yeni_kapasite = pq->kapasite * 2;
        Kargo **yeni_dizi = (Kargo **)realloc(pq->dizi, yeni_kapasite * sizeof(Kargo *));
        if (yeni_dizi == NULL) {
            return 0;
        }
        pq->dizi = yeni_dizi;
        pq->kapasite = yeni_kapasite;
    }

    pq->dizi[pq->boyut] = kargo;
    yukari_tasi(pq, pq->boyut);
    pq->boyut++;
    return 1;
}

int heap_ekle(OncelikKuyrugu *pq, Kargo *kargo) {
    return heap_ic_ekle(pq, kargo, 1);
}

int heap_ekle_hizli(OncelikKuyrugu *pq, Kargo *kargo) {
    return heap_ic_ekle(pq, kargo, 0);
}

Kargo *heap_en_oncelikli_gor(const OncelikKuyrugu *pq) {
    if (pq == NULL || pq->boyut == 0) {
        return NULL;
    }
    return pq->dizi[0];
}

Kargo *heap_en_oncelikli_cikar(OncelikKuyrugu *pq) {
    Kargo *kok;

    if (pq == NULL || pq->boyut == 0) {
        return NULL;
    }

    kok = pq->dizi[0];
    pq->boyut--;
    if (pq->boyut > 0) {
        pq->dizi[0] = pq->dizi[pq->boyut];
        asagi_tasi(pq, 0);
    }
    return kok;
}

Kargo *heap_ara(const OncelikKuyrugu *pq, const char *takip_no) {
    size_t i;

    if (pq == NULL || takip_no == NULL) {
        return NULL;
    }

    for (i = 0; i < pq->boyut; i++) {
        if (metin_esit_duyarsiz(pq->dizi[i]->takip_no, takip_no)) {
            return pq->dizi[i];
        }
    }
    return NULL;
}

int heap_sil(OncelikKuyrugu *pq, const char *takip_no) {
    size_t i;

    if (pq == NULL || takip_no == NULL) {
        return 0;
    }

    for (i = 0; i < pq->boyut; i++) {
        if (metin_esit_duyarsiz(pq->dizi[i]->takip_no, takip_no)) {
            pq->boyut--;
            if (i < pq->boyut) {
                pq->dizi[i] = pq->dizi[pq->boyut];
                yukari_tasi(pq, i);
                asagi_tasi(pq, i);
            }
            return 1;
        }
    }
    return 0;
}

void heap_yazdir(const OncelikKuyrugu *pq, size_t limit) {
    size_t i;
    size_t gosterilecek;

    if (pq == NULL || pq->boyut == 0) {
        printf("[BILGI] Oncelik kuyrugu su anda bos.\n");
        return;
    }

    gosterilecek = (limit > 0 && limit < pq->boyut) ? limit : pq->boyut;
    printf("[Min-Heap Durumu] Toplam bekleyen: %zu | Ilk %zu dugum:\n",
           pq->boyut, gosterilecek);
    printf("%-6s | %-11s | %-17s | %-10s | %-12s -> %-12s\n",
           "Indeks", "Takip No", "Tur", "Oncelik", "Kaynak", "Hedef");
    printf("------------------------------------------------------------------------------------\n");

    for (i = 0; i < gosterilecek; i++) {
        const Kargo *k = pq->dizi[i];
        printf("[%4zu] | %-11s | %-17s | %-10s | %-12s -> %-12s\n",
               i, k->takip_no, kargo_tip_adi(k), oncelik_metin(k->oncelik),
               k->kaynak_sehir, k->hedef_sehir);
    }
}

static void heap_dugum_ciz(const OncelikKuyrugu *pq, size_t indeks,
                           const char *on_ek, int son_mu,
                           size_t derinlik, size_t max_derinlik,
                           const char *dal_etiketi) {
    char yeni_on_ek[256];
    const Kargo *k;
    size_t sol;
    size_t sag;
    int sol_var;
    int sag_var;

    if (indeks >= pq->boyut || derinlik > max_derinlik) {
        return;
    }

    k = pq->dizi[indeks];
    printf("%s%s[%s] %s (%s | %s)\n",
           on_ek,
           derinlik == 0 ? "" : (son_mu ? "`-- " : "|-- "),
           dal_etiketi,
           k->takip_no,
           oncelik_metin(k->oncelik),
           kargo_tip_adi(k));

    if (derinlik == max_derinlik) {
        return;
    }

    sol = 2 * indeks + 1;
    sag = 2 * indeks + 2;
    sol_var = (sol < pq->boyut);
    sag_var = (sag < pq->boyut);

    if (derinlik == 0) {
        snprintf(yeni_on_ek, sizeof(yeni_on_ek), "  ");
    } else {
        snprintf(yeni_on_ek, sizeof(yeni_on_ek), "%s%s",
                 on_ek, son_mu ? "    " : "|   ");
    }

    if (sol_var) {
        heap_dugum_ciz(pq, sol, yeni_on_ek, !sag_var, derinlik + 1, max_derinlik, "Sol");
    }
    if (sag_var) {
        heap_dugum_ciz(pq, sag, yeni_on_ek, 1, derinlik + 1, max_derinlik, "Sag");
    }
}

void heap_agac_gorsellestir(const OncelikKuyrugu *pq, size_t max_derinlik) {
    if (pq == NULL || pq->boyut == 0) {
        printf("[BILGI] Oncelik kuyrugu bos, cizilecek agac yok.\n");
        return;
    }
    printf("\n=== MIN-HEAP AGAC GORSELLESTIRME (Ilk %zu Seviye) ===\n", max_derinlik + 1);
    heap_dugum_ciz(pq, 0, "", 1, 0, max_derinlik, "Kok");
}

void heap_yok_et(OncelikKuyrugu *pq) {
    if (pq == NULL) {
        return;
    }
    free(pq->dizi);
    free(pq);
}
