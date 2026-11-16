#include "arayuz.h"

#include <stdio.h>

void arayuz_baslat(IRaporlanabilir *arayuz, const IRaporlanabilirVTable *vptr, const void *nesne) {
    if (arayuz == NULL) {
        return;
    }
    arayuz->vptr = vptr;
    arayuz->nesne = nesne;
}

const char *arayuz_tur_adi(const IRaporlanabilir *arayuz) {
    if (arayuz == NULL || arayuz->vptr == NULL || arayuz->vptr->rapor_tur_adi == NULL) {
        return "Tanimsiz";
    }
    return arayuz->vptr->rapor_tur_adi(arayuz->nesne);
}

void arayuz_ozet_yazdir(const IRaporlanabilir *arayuz) {
    if (arayuz == NULL || arayuz->vptr == NULL || arayuz->vptr->ozet_rapor_yazdir == NULL) {
        return;
    }
    arayuz->vptr->ozet_rapor_yazdir(arayuz->nesne);
}

void arayuz_detayli_yazdir(const IRaporlanabilir *arayuz) {
    if (arayuz == NULL || arayuz->vptr == NULL || arayuz->vptr->detayli_rapor_yazdir == NULL) {
        return;
    }
    arayuz->vptr->detayli_rapor_yazdir(arayuz->nesne);
}

int arayuz_csv_olustur(const IRaporlanabilir *arayuz, char *tampon, size_t boyut) {
    if (arayuz == NULL || arayuz->vptr == NULL || arayuz->vptr->csv_satir_olustur == NULL) {
        return 0;
    }
    return arayuz->vptr->csv_satir_olustur(arayuz->nesne, tampon, boyut);
}
