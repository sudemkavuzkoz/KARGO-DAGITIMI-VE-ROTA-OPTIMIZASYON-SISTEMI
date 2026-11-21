#ifndef KARGO_H
#define KARGO_H

#include "arayuz.h"
#include "ortak.h"

typedef struct Kargo Kargo;

/**
 * Soyut Kargo Sinifi Sanal Metot Tablosu (VTable)
 * Alt siniflar bu soyut metotlari kendi davranislarina gore ezer (override).
 */
typedef struct KargoVTable {
    double (*ucret_hesapla)(const Kargo *self);
    int (*teslim_suresi_hesapla)(const Kargo *self);
    const char *(*tip_adi_getir)(const Kargo *self);
    void (*ozel_bilgi_yazdir)(const Kargo *self);
    int (*csv_ek_alan_yaz)(const Kargo *self, char *tampon, size_t boyut);
    void (*yok_et)(Kargo *self);
} KargoVTable;

/**
 * Soyut Sinif (Abstract Class): Kargo
 * Dogrudan nesnesi olusturulamaz; yalnizca alt siniflar tarafindan
 * kargo_base_init (super kurucu) cagrisi ile baslatilir.
 * Ayrica IRaporlanabilir arayuzunu uygular.
 */
struct Kargo {
    const KargoVTable *vptr;
    IRaporlanabilir rapor_arayuzu;

    char takip_no[24];
    char gonderici[64];
    char alici[64];
    char kaynak_sehir[48];
    char hedef_sehir[48];
    double agirlik_kg;
    double mesafe_km;
    OncelikSeviyesi oncelik;
    KargoDurumu durum;
    KargoTipi tip;
    unsigned long kayit_sirasi;
};

/* --- Alt Sinif 1: StandartKargo (Kargo'dan kalitim alir) --- */
typedef struct StandartKargo {
    Kargo base; /* Kalitim: ust sinif her zaman ilk uye */
    int sigortali_mi;
} StandartKargo;

/* --- Alt Sinif 2: EkspresKargo (Kargo'dan kalitim alir) --- */
typedef struct EkspresKargo {
    Kargo base; /* Kalitim: ust sinif her zaman ilk uye */
    double hiz_katsayisi;
    int max_saat_garantisi;
} EkspresKargo;

/* --- Alt Sinif 3: KirilabilirKargo (Kargo'dan kalitim alir) --- */
typedef struct KirilabilirKargo {
    Kargo base; /* Kalitim: ust sinif her zaman ilk uye */
    double kirilganlik_derecesi; /* 1.0 - 5.0 hassasiyet seviyesi */
    int ozel_paketleme_mi;       /* 1: Darbe emici ozel kasa, 0: Standart koruma */
} KirilabilirKargo;

/* Korumali Ust Sinif Kurucusu (super) */
void kargo_base_init(Kargo *self,
                     const KargoVTable *vptr,
                     KargoTipi tip,
                     const char *takip_no,
                     const char *gonderici,
                     const char *alici,
                     const char *kaynak_sehir,
                     const char *hedef_sehir,
                     double agirlik_kg,
                     double mesafe_km,
                     OncelikSeviyesi oncelik,
                     KargoDurumu durum,
                     unsigned long kayit_sirasi);

/* Somut Alt Sinif Kuruculari (Dinamik bellek ile nesne olusturur) */
Kargo *standart_kargo_olustur(const char *takip_no,
                              const char *gonderici,
                              const char *alici,
                              const char *kaynak_sehir,
                              const char *hedef_sehir,
                              double agirlik_kg,
                              double mesafe_km,
                              OncelikSeviyesi oncelik,
                              KargoDurumu durum,
                              unsigned long kayit_sirasi,
                              int sigortali_mi);

Kargo *ekspres_kargo_olustur(const char *takip_no,
                             const char *gonderici,
                             const char *alici,
                             const char *kaynak_sehir,
                             const char *hedef_sehir,
                             double agirlik_kg,
                             double mesafe_km,
                             OncelikSeviyesi oncelik,
                             KargoDurumu durum,
                             unsigned long kayit_sirasi,
                             double hiz_katsayisi,
                             int max_saat_garantisi);

Kargo *kirilabilir_kargo_olustur(const char *takip_no,
                                 const char *gonderici,
                                 const char *alici,
                                 const char *kaynak_sehir,
                                 const char *hedef_sehir,
                                 double agirlik_kg,
                                 double mesafe_km,
                                 OncelikSeviyesi oncelik,
                                 KargoDurumu durum,
                                 unsigned long kayit_sirasi,
                                 double kirilganlik_derecesi,
                                 int ozel_paketleme_mi);

/* Polimorfik Arayuz Fonksiyonlari */
double kargo_ucret_hesapla(const Kargo *k);
int kargo_teslim_suresi_hesapla(const Kargo *k);
const char *kargo_tip_adi(const Kargo *k);
void kargo_yazdir(const Kargo *k);
void kargo_ozet_yazdir(const Kargo *k);
void kargo_yok_et(Kargo *k);
const IRaporlanabilir *kargo_rapor_arayuzu(const Kargo *k);

#endif /* KARGO_H */
