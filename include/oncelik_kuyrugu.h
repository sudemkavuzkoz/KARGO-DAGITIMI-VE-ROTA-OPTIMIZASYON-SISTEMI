#ifndef ONCELIK_KUYRUGU_H
#define ONCELIK_KUYRUGU_H

#include "kargo.h"
#include <stddef.h>

/**
 * Min-Heap Tabanli Oncelikli Kuyruk
 * Acil ve yuksek oncelikli kargolarin dagitima cikarilmasini yonetir.
 * Dinamik dizi (Kargo **) uzerinde realloc ile buyur.
 */
typedef struct OncelikKuyrugu {
    Kargo **dizi;
    size_t boyut;
    size_t kapasite;
} OncelikKuyrugu;

OncelikKuyrugu *heap_olustur(size_t baslangic_kapasite);
int heap_ekle(OncelikKuyrugu *pq, Kargo *kargo);
int heap_ekle_hizli(OncelikKuyrugu *pq, Kargo *kargo);
Kargo *heap_en_oncelikli_gor(const OncelikKuyrugu *pq);
Kargo *heap_en_oncelikli_cikar(OncelikKuyrugu *pq);
Kargo *heap_ara(const OncelikKuyrugu *pq, const char *takip_no);
int heap_sil(OncelikKuyrugu *pq, const char *takip_no);
void heap_yazdir(const OncelikKuyrugu *pq, size_t limit);
void heap_agac_gorsellestir(const OncelikKuyrugu *pq, size_t max_derinlik);
void heap_yok_et(OncelikKuyrugu *pq);

#endif /* ONCELIK_KUYRUGU_H */
