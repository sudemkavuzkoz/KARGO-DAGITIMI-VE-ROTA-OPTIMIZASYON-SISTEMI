#ifndef ISLEM_YIGITI_H
#define ISLEM_YIGITI_H

#include "kargo.h"
#include <stddef.h>

/**
 * Yigit (Stack - LIFO): Islem Gecmisi / Geri Al (Undo) Yigiti
 *
 * Kullanici islemleri (kargo ekleme, silme, dagitima cikarma) bu yigita itilir (push);
 * "Geri Al" komutu son islemi yigittan cikarip (pop) tersini uygular.
 * Dinamik dizi (realloc) tabanlidir; kapasite dolunca en eski islem unutulur.
 */
typedef enum {
    ISLEM_EKLE = 1,
    ISLEM_SIL = 2,
    ISLEM_DAGITIMA_CIKAR = 3,
    ISLEM_TESLIM_ET = 4
} IslemTipi;

typedef struct IslemKaydi {
    IslemTipi tip;
    Kargo *kargo;
    int kargo_sahibi_mi; /* 1: ISLEM_SIL kaydi kargo nesnesinin sahibidir (bellek burada tutulur) */
} IslemKaydi;

typedef struct IslemYigiti {
    IslemKaydi *dizi;
    size_t boyut;
    size_t kapasite;
    size_t azami_boyut;
} IslemYigiti;

IslemYigiti *yigit_olustur(size_t azami_boyut);
int yigit_push(IslemYigiti *y, IslemTipi tip, Kargo *kargo, int kargo_sahibi_mi);
int yigit_pop(IslemYigiti *y, IslemKaydi *cikti);
const IslemKaydi *yigit_peek(const IslemYigiti *y);
int yigit_bos_mu(const IslemYigiti *y);
int yigit_takip_var_mi(const IslemYigiti *y, const char *takip_no);
const char *islem_tipi_metin(IslemTipi tip);
void yigit_yazdir(const IslemYigiti *y, size_t limit);
void yigit_yok_et(IslemYigiti *y);

#endif /* ISLEM_YIGITI_H */
