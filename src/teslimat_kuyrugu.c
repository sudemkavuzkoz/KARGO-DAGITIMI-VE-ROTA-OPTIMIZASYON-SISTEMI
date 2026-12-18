#include "teslimat_kuyrugu.h"

#include <stdio.h>
#include <stdlib.h>

TeslimatKuyrugu *kuyruk_olustur(void) {
    TeslimatKuyrugu *q = (TeslimatKuyrugu *)malloc(sizeof(TeslimatKuyrugu));
    if (q == NULL) {
        return NULL;
    }
    q->on = NULL;
    q->arka = NULL;
    q->boyut = 0;
    return q;
}

int kuyruk_enqueue(TeslimatKuyrugu *q, Kargo *kargo) {
    KuyrukDugum *yeni;

    if (q == NULL || kargo == NULL) {
        return 0;
    }
    yeni = (KuyrukDugum *)malloc(sizeof(KuyrukDugum));
    if (yeni == NULL) {
        return 0;
    }
    yeni->veri = kargo;
    yeni->sonraki = NULL;

    if (q->arka != NULL) {
        q->arka->sonraki = yeni;
    } else {
        q->on = yeni;
    }
    q->arka = yeni;
    q->boyut++;
    return 1;
}

int kuyruk_enqueue_on(TeslimatKuyrugu *q, Kargo *kargo) {
    KuyrukDugum *yeni;

    if (q == NULL || kargo == NULL) {
        return 0;
    }
    yeni = (KuyrukDugum *)malloc(sizeof(KuyrukDugum));
    if (yeni == NULL) {
        return 0;
    }
    yeni->veri = kargo;
    yeni->sonraki = q->on;
    q->on = yeni;
    if (q->arka == NULL) {
        q->arka = yeni;
    }
    q->boyut++;
    return 1;
}

Kargo *kuyruk_dequeue(TeslimatKuyrugu *q) {
    KuyrukDugum *eski;
    Kargo *veri;

    if (q == NULL || q->on == NULL) {
        return NULL;
    }
    eski = q->on;
    veri = eski->veri;
    q->on = eski->sonraki;
    if (q->on == NULL) {
        q->arka = NULL;
    }
    free(eski);
    q->boyut--;
    return veri;
}

Kargo *kuyruk_peek(const TeslimatKuyrugu *q) {
    if (q == NULL || q->on == NULL) {
        return NULL;
    }
    return q->on->veri;
}

int kuyruk_bos_mu(const TeslimatKuyrugu *q) {
    return q == NULL || q->on == NULL;
}

Kargo *kuyruk_ara(const TeslimatKuyrugu *q, const char *takip_no) {
    const KuyrukDugum *g;
    if (q == NULL || takip_no == NULL) {
        return NULL;
    }
    for (g = q->on; g != NULL; g = g->sonraki) {
        if (metin_esit_duyarsiz(g->veri->takip_no, takip_no)) {
            return g->veri;
        }
    }
    return NULL;
}

/* Kuyrugun ortasindaki bir kargoyu (silme / geri alma durumlari icin) cikarir. */
int kuyruk_sil(TeslimatKuyrugu *q, const char *takip_no) {
    KuyrukDugum *onceki = NULL;
    KuyrukDugum *g;

    if (q == NULL || takip_no == NULL) {
        return 0;
    }
    for (g = q->on; g != NULL; onceki = g, g = g->sonraki) {
        if (metin_esit_duyarsiz(g->veri->takip_no, takip_no)) {
            if (onceki != NULL) {
                onceki->sonraki = g->sonraki;
            } else {
                q->on = g->sonraki;
            }
            if (g == q->arka) {
                q->arka = onceki;
            }
            free(g);
            q->boyut--;
            return 1;
        }
    }
    return 0;
}

void kuyruk_yazdir(const TeslimatKuyrugu *q, size_t limit) {
    const KuyrukDugum *g;
    size_t sira = 0;

    if (kuyruk_bos_mu(q)) {
        printf("[BILGI] Teslimat kuyrugu bos (dagitimda bekleyen arac yuku yok).\n");
        return;
    }

    printf("=== TESLIMAT KUYRUGU (QUEUE - FIFO) | Bekleyen: %zu ===\n", q->boyut);
    printf("  ON (siradaki teslimat) -> ... -> ARKA\n");
    for (g = q->on; g != NULL; g = g->sonraki) {
        if (limit > 0 && sira >= limit) {
            printf("  ... (%zu kargo daha)\n", q->boyut - sira);
            break;
        }
        printf("  %s %2zu. %s | %s -> %s | %s\n",
               (sira == 0) ? "ON >" : "    ", sira + 1,
               g->veri->takip_no, g->veri->kaynak_sehir, g->veri->hedef_sehir,
               kargo_tip_adi(g->veri));
        sira++;
    }
}

void kuyruk_yok_et(TeslimatKuyrugu *q) {
    KuyrukDugum *g;
    KuyrukDugum *sonraki;

    if (q == NULL) {
        return;
    }
    g = q->on;
    while (g != NULL) {
        sonraki = g->sonraki;
        free(g);
        g = sonraki;
    }
    free(q);
}
