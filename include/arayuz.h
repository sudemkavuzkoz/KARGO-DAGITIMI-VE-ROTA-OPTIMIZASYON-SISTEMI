#ifndef ARAYUZ_H
#define ARAYUZ_H

#include <stddef.h>

/**
 * IRaporlanabilir Arayuzu (Interface)
 *
 * Farkli veri modelleri (Kargo alt siniflari, SehirGrafi vb.) tarafindan
 * uygulanabilen ortak raporlama sozlesmesidir.
 */
typedef struct IRaporlanabilirVTable {
    const char *(*rapor_tur_adi)(const void *nesne);
    void (*ozet_rapor_yazdir)(const void *nesne);
    void (*detayli_rapor_yazdir)(const void *nesne);
    int (*csv_satir_olustur)(const void *nesne, char *tampon, size_t boyut);
} IRaporlanabilirVTable;

typedef struct IRaporlanabilir {
    const IRaporlanabilirVTable *vptr;
    const void *nesne;
} IRaporlanabilir;

/* Arayuz uzerinden polimorfik cagri yardimcilari */
void arayuz_baslat(IRaporlanabilir *arayuz, const IRaporlanabilirVTable *vptr, const void *nesne);
const char *arayuz_tur_adi(const IRaporlanabilir *arayuz);
void arayuz_ozet_yazdir(const IRaporlanabilir *arayuz);
void arayuz_detayli_yazdir(const IRaporlanabilir *arayuz);
int arayuz_csv_olustur(const IRaporlanabilir *arayuz, char *tampon, size_t boyut);

#endif /* ARAYUZ_H */
