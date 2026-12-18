#ifndef TESLIMAT_KUYRUGU_H
#define TESLIMAT_KUYRUGU_H

#include "kargo.h"
#include <stddef.h>

/**
 * Kuyruk (Queue - FIFO): Teslimat Arac Kuyrugu
 *
 * Min-Heap'ten "dagitima cikarilan" kargolar bu kuyruga girer (enqueue);
 * kurye teslim ettikce kuyrugun onundeki kargo cikar (dequeue) ve durumu
 * "Teslim Edildi" olur. Tek yonlu bagli liste tabanlidir (on / arka isaretcileri).
 * Kuyruk kargo nesnelerinin SAHIBI degildir (yalnizca isaret eder).
 */
typedef struct KuyrukDugum {
    Kargo *veri;
    struct KuyrukDugum *sonraki;
} KuyrukDugum;

typedef struct TeslimatKuyrugu {
    KuyrukDugum *on;
    KuyrukDugum *arka;
    size_t boyut;
} TeslimatKuyrugu;

TeslimatKuyrugu *kuyruk_olustur(void);
int kuyruk_enqueue(TeslimatKuyrugu *q, Kargo *kargo);
int kuyruk_enqueue_on(TeslimatKuyrugu *q, Kargo *kargo);
Kargo *kuyruk_dequeue(TeslimatKuyrugu *q);
Kargo *kuyruk_peek(const TeslimatKuyrugu *q);
int kuyruk_bos_mu(const TeslimatKuyrugu *q);
int kuyruk_sil(TeslimatKuyrugu *q, const char *takip_no);
Kargo *kuyruk_ara(const TeslimatKuyrugu *q, const char *takip_no);
void kuyruk_yazdir(const TeslimatKuyrugu *q, size_t limit);
void kuyruk_yok_et(TeslimatKuyrugu *q);

#endif /* TESLIMAT_KUYRUGU_H */
