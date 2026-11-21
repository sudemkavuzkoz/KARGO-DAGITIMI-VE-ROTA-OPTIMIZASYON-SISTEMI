#include "kargo.h"

#include <stdio.h>
#include <stdlib.h>

/* =========================================================================
 * IRaporlanabilir Arayuzu Uygulamasi (Kargo sinif hiyerarsisi icin)
 * ========================================================================= */

static const char *kargo_rapor_tur_adi(const void *nesne) {
    const Kargo *k = (const Kargo *)nesne;
    return kargo_tip_adi(k);
}

static void kargo_rapor_ozet(const void *nesne) {
    const Kargo *k = (const Kargo *)nesne;
    kargo_ozet_yazdir(k);
}

static void kargo_rapor_detayli(const void *nesne) {
    const Kargo *k = (const Kargo *)nesne;
    kargo_yazdir(k);
}

static int kargo_rapor_csv_satir(const void *nesne, char *tampon, size_t boyut) {
    const Kargo *k = (const Kargo *)nesne;
    char ek_alan[64] = ",0,0";
    int yazilan;

    if (k == NULL || tampon == NULL || boyut == 0) {
        return 0;
    }

    if (k->vptr != NULL && k->vptr->csv_ek_alan_yaz != NULL) {
        k->vptr->csv_ek_alan_yaz(k, ek_alan, sizeof(ek_alan));
    }

    yazilan = snprintf(tampon, boyut,
                       "%s,%d,%s,%s,%s,%s,%.2f,%.2f,%d,%d%s",
                       k->takip_no,
                       (int)k->tip,
                       k->gonderici,
                       k->alici,
                       k->kaynak_sehir,
                       k->hedef_sehir,
                       k->agirlik_kg,
                       k->mesafe_km,
                       (int)k->oncelik,
                       (int)k->durum,
                       ek_alan);
    return (yazilan > 0 && (size_t)yazilan < boyut) ? 1 : 0;
}

static const IRaporlanabilirVTable KARGO_RAPOR_VTABLE = {
    kargo_rapor_tur_adi,
    kargo_rapor_ozet,
    kargo_rapor_detayli,
    kargo_rapor_csv_satir
};

/* =========================================================================
 * Soyut Ust Sinif Kurucusu (super)
 * ========================================================================= */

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
                     unsigned long kayit_sirasi) {
    if (self == NULL) {
        return;
    }
    self->vptr = vptr;
    arayuz_baslat(&self->rapor_arayuzu, &KARGO_RAPOR_VTABLE, self);

    guvenli_strncpy(self->takip_no, takip_no, sizeof(self->takip_no));
    guvenli_strncpy(self->gonderici, gonderici, sizeof(self->gonderici));
    guvenli_strncpy(self->alici, alici, sizeof(self->alici));
    guvenli_strncpy(self->kaynak_sehir, kaynak_sehir, sizeof(self->kaynak_sehir));
    guvenli_strncpy(self->hedef_sehir, hedef_sehir, sizeof(self->hedef_sehir));

    self->agirlik_kg = agirlik_kg > 0.0 ? agirlik_kg : 0.1;
    self->mesafe_km = mesafe_km >= 0.0 ? mesafe_km : 0.0;
    self->oncelik = oncelik;
    self->durum = durum;
    self->tip = tip;
    self->kayit_sirasi = kayit_sirasi;
}

/* =========================================================================
 * Alt Sinif 1: StandartKargo (Metot Ezme / Override)
 * ========================================================================= */

static double standart_ucret_hesapla(const Kargo *self) {
    const StandartKargo *sk = (const StandartKargo *)self;
    double sigorta = sk->sigortali_mi ? 25.0 : 0.0;
    return 35.0 + (self->agirlik_kg * 12.0) + (self->mesafe_km * 0.15) + sigorta;
}

static int standart_teslim_suresi_hesapla(const Kargo *self) {
    int saat = 24 + (int)(self->mesafe_km / 35.0);
    return saat < 12 ? 12 : saat;
}

static const char *standart_tip_adi(const Kargo *self) {
    (void)self;
    return "Standart Kargo";
}

static void standart_ozel_bilgi_yazdir(const Kargo *self) {
    const StandartKargo *sk = (const StandartKargo *)self;
    printf("  Sigorta Durumu  : %s\n", sk->sigortali_mi ? "Sigortali (+25.00 TL)" : "Sigortasiz");
}

static int standart_csv_ek_alan(const Kargo *self, char *tampon, size_t boyut) {
    const StandartKargo *sk = (const StandartKargo *)self;
    return snprintf(tampon, boyut, ",%d,0", sk->sigortali_mi) > 0;
}

static void standart_yok_et(Kargo *self) {
    free((StandartKargo *)self);
}

static const KargoVTable STANDART_KARGO_VTABLE = {
    standart_ucret_hesapla,
    standart_teslim_suresi_hesapla,
    standart_tip_adi,
    standart_ozel_bilgi_yazdir,
    standart_csv_ek_alan,
    standart_yok_et
};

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
                              int sigortali_mi) {
    StandartKargo *nesne = (StandartKargo *)malloc(sizeof(StandartKargo));
    if (nesne == NULL) {
        return NULL;
    }
    kargo_base_init(&nesne->base, &STANDART_KARGO_VTABLE, KARGO_TIP_STANDART,
                    takip_no, gonderici, alici, kaynak_sehir, hedef_sehir,
                    agirlik_kg, mesafe_km, oncelik, durum, kayit_sirasi);
    nesne->sigortali_mi = sigortali_mi ? 1 : 0;
    return &nesne->base;
}

/* =========================================================================
 * Alt Sinif 2: EkspresKargo (Metot Ezme / Override)
 * ========================================================================= */

static double ekspres_ucret_hesapla(const Kargo *self) {
    const EkspresKargo *ek = (const EkspresKargo *)self;
    double temel = 60.0 + (self->agirlik_kg * 18.0) + (self->mesafe_km * 0.25);
    return temel * ek->hiz_katsayisi;
}

static int ekspres_teslim_suresi_hesapla(const Kargo *self) {
    const EkspresKargo *ek = (const EkspresKargo *)self;
    double bolen = 75.0 * (ek->hiz_katsayisi > 0.5 ? ek->hiz_katsayisi : 1.0);
    int saat = 2 + (int)(self->mesafe_km / bolen);
    if (saat > ek->max_saat_garantisi && ek->max_saat_garantisi > 0) {
        saat = ek->max_saat_garantisi;
    }
    return saat < 2 ? 2 : saat;
}

static const char *ekspres_tip_adi(const Kargo *self) {
    (void)self;
    return "Ekspres Kargo";
}

static void ekspres_ozel_bilgi_yazdir(const Kargo *self) {
    const EkspresKargo *ek = (const EkspresKargo *)self;
    printf("  Hiz Katsayisi   : %.2fx | Max Garanti: %d saat\n",
           ek->hiz_katsayisi, ek->max_saat_garantisi);
}

static int ekspres_csv_ek_alan(const Kargo *self, char *tampon, size_t boyut) {
    const EkspresKargo *ek = (const EkspresKargo *)self;
    return snprintf(tampon, boyut, ",%.2f,%d", ek->hiz_katsayisi, ek->max_saat_garantisi) > 0;
}

static void ekspres_yok_et(Kargo *self) {
    free((EkspresKargo *)self);
}

static const KargoVTable EKSPRES_KARGO_VTABLE = {
    ekspres_ucret_hesapla,
    ekspres_teslim_suresi_hesapla,
    ekspres_tip_adi,
    ekspres_ozel_bilgi_yazdir,
    ekspres_csv_ek_alan,
    ekspres_yok_et
};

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
                             int max_saat_garantisi) {
    EkspresKargo *nesne = (EkspresKargo *)malloc(sizeof(EkspresKargo));
    if (nesne == NULL) {
        return NULL;
    }
    kargo_base_init(&nesne->base, &EKSPRES_KARGO_VTABLE, KARGO_TIP_EKSPRES,
                    takip_no, gonderici, alici, kaynak_sehir, hedef_sehir,
                    agirlik_kg, mesafe_km, oncelik, durum, kayit_sirasi);
    nesne->hiz_katsayisi = hiz_katsayisi > 1.0 ? hiz_katsayisi : 1.5;
    nesne->max_saat_garantisi = max_saat_garantisi > 0 ? max_saat_garantisi : 24;
    return &nesne->base;
}

/* =========================================================================
 * Alt Sinif 3: KirilabilirKargo (Metot Ezme / Override)
 * ========================================================================= */

static double kirilabilir_ucret_hesapla(const Kargo *self) {
    const KirilabilirKargo *kk = (const KirilabilirKargo *)self;
    double koruma_bedeli = 45.0 + (kk->kirilganlik_derecesi * 15.0) +
                           (kk->ozel_paketleme_mi ? 40.0 : 0.0);
    return koruma_bedeli + (self->agirlik_kg * 14.0) + (self->mesafe_km * 0.20);
}

static int kirilabilir_teslim_suresi_hesapla(const Kargo *self) {
    const KirilabilirKargo *kk = (const KirilabilirKargo *)self;
    int saat = 28 + (int)(self->mesafe_km / 30.0) + (kk->ozel_paketleme_mi ? 4 : 2);
    return saat < 16 ? 16 : saat;
}

static const char *kirilabilir_tip_adi(const Kargo *self) {
    (void)self;
    return "Kirilabilir Kargo";
}

static void kirilabilir_ozel_bilgi_yazdir(const Kargo *self) {
    const KirilabilirKargo *kk = (const KirilabilirKargo *)self;
    printf("  Hassasiyet      : %.1f / 5.0 | Ozel Kasa: %s\n",
           kk->kirilganlik_derecesi,
           kk->ozel_paketleme_mi ? "Evet (+40.00 TL)" : "Hayir");
}

static int kirilabilir_csv_ek_alan(const Kargo *self, char *tampon, size_t boyut) {
    const KirilabilirKargo *kk = (const KirilabilirKargo *)self;
    return snprintf(tampon, boyut, ",%.2f,%d", kk->kirilganlik_derecesi, kk->ozel_paketleme_mi) > 0;
}

static void kirilabilir_yok_et(Kargo *self) {
    free((KirilabilirKargo *)self);
}

static const KargoVTable KIRILABILIR_KARGO_VTABLE = {
    kirilabilir_ucret_hesapla,
    kirilabilir_teslim_suresi_hesapla,
    kirilabilir_tip_adi,
    kirilabilir_ozel_bilgi_yazdir,
    kirilabilir_csv_ek_alan,
    kirilabilir_yok_et
};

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
                                 int ozel_paketleme_mi) {
    KirilabilirKargo *nesne = (KirilabilirKargo *)malloc(sizeof(KirilabilirKargo));
    if (nesne == NULL) {
        return NULL;
    }
    kargo_base_init(&nesne->base, &KIRILABILIR_KARGO_VTABLE, KARGO_TIP_KIRILABILIR,
                    takip_no, gonderici, alici, kaynak_sehir, hedef_sehir,
                    agirlik_kg, mesafe_km, oncelik, durum, kayit_sirasi);
    if (kirilganlik_derecesi < 1.0) kirilganlik_derecesi = 1.0;
    if (kirilganlik_derecesi > 5.0) kirilganlik_derecesi = 5.0;
    nesne->kirilganlik_derecesi = kirilganlik_derecesi;
    nesne->ozel_paketleme_mi = ozel_paketleme_mi ? 1 : 0;
    return &nesne->base;
}

/* =========================================================================
 * Polimorfik Yardimci Fonksiyonlar
 * ========================================================================= */

double kargo_ucret_hesapla(const Kargo *k) {
    if (k == NULL || k->vptr == NULL || k->vptr->ucret_hesapla == NULL) {
        return 0.0;
    }
    return k->vptr->ucret_hesapla(k);
}

int kargo_teslim_suresi_hesapla(const Kargo *k) {
    if (k == NULL || k->vptr == NULL || k->vptr->teslim_suresi_hesapla == NULL) {
        return 0;
    }
    return k->vptr->teslim_suresi_hesapla(k);
}

const char *kargo_tip_adi(const Kargo *k) {
    if (k == NULL || k->vptr == NULL || k->vptr->tip_adi_getir == NULL) {
        return "Bilinmeyen Tip";
    }
    return k->vptr->tip_adi_getir(k);
}

void kargo_yazdir(const Kargo *k) {
    if (k == NULL) {
        return;
    }
    printf("------------------------------------------------------------\n");
    printf("  Takip No        : %s (%s)\n", k->takip_no, kargo_tip_adi(k));
    printf("  Gonderici->Alici: %s -> %s\n", k->gonderici, k->alici);
    printf("  Rota            : %s -> %s (%.1f km)\n",
           k->kaynak_sehir, k->hedef_sehir, k->mesafe_km);
    printf("  Agirlik         : %.2f kg | Oncelik: %s\n",
           k->agirlik_kg, oncelik_metin(k->oncelik));
    printf("  Durum           : %s\n", kargo_durumu_metin(k->durum));
    if (k->vptr != NULL && k->vptr->ozel_bilgi_yazdir != NULL) {
        k->vptr->ozel_bilgi_yazdir(k);
    }
    printf("  Hesaplanan Ucret: %.2f TL | Tahmini Sure: %d saat\n",
           kargo_ucret_hesapla(k), kargo_teslim_suresi_hesapla(k));
    printf("------------------------------------------------------------\n");
}

void kargo_ozet_yazdir(const Kargo *k) {
    if (k == NULL) {
        return;
    }
    printf("%-11s | %-17s | %-12s -> %-12s | %6.1f kg | %-10s | %-13s | %8.2f TL\n",
           k->takip_no,
           kargo_tip_adi(k),
           k->kaynak_sehir,
           k->hedef_sehir,
           k->agirlik_kg,
           oncelik_metin(k->oncelik),
           kargo_durumu_metin(k->durum),
           kargo_ucret_hesapla(k));
}

void kargo_yok_et(Kargo *k) {
    if (k == NULL) {
        return;
    }
    if (k->vptr != NULL && k->vptr->yok_et != NULL) {
        k->vptr->yok_et(k);
    } else {
        free(k);
    }
}

const IRaporlanabilir *kargo_rapor_arayuzu(const Kargo *k) {
    if (k == NULL) {
        return NULL;
    }
    return &k->rapor_arayuzu;
}
