#ifndef ORTAK_H
#define ORTAK_H

#include <stddef.h>

/**
 * Kargo alt sinif turlerini temsil eden numaralandirma.
 */
typedef enum {
    KARGO_TIP_STANDART = 0,
    KARGO_TIP_EKSPRES = 1,
    KARGO_TIP_KIRILABILIR = 2
} KargoTipi;

/**
 * Kargonun dagitim surecindeki durumunu temsil eder.
 */
typedef enum {
    DURUM_BEKLEMEDE = 0,
    DURUM_DAGITIMDA = 1,
    DURUM_TESLIM_EDILDI = 2,
    DURUM_IPTAL = 3
} KargoDurumu;

/**
 * Min-Heap oncelik kuyrugu icin oncelik seviyeleri.
 * Sayisal deger kuculdukce oncelik artar (1 = en yuksek oncelik).
 */
typedef enum {
    ONCELIK_ACIL = 1,
    ONCELIK_YUKSEK = 2,
    ONCELIK_NORMAL = 3
} OncelikSeviyesi;

/* Konsol cikti kodlamasini UTF-8 olarak ayarlar (Windows uyumlulugu). */
void konsol_utf8_ayarla(void);

/* ISO C99 uyumlu guvenli string kopyalama ve duplikasyon fonksiyonlari. */
char *guvenli_strdup(const char *kaynak);
void guvenli_strncpy(char *hedef, const char *kaynak, size_t boyut);
int metin_esit_duyarsiz(const char *a, const char *b);
void metin_turkce_katla(const char *girdi, char *cikti, size_t boyut);
int metin_esit_turkce_duyarsiz(const char *a, const char *b);
int metin_icerir_turkce_duyarsiz(const char *metin, const char *aranan);
void metin_bosluk_kirp(char *metin);
void metin_virgul_temizle(char *metin);
void satir_sonu_temizle(char *metin);

/* Enum -> okunabilir metin donusturuculeri. */
const char *kargo_durumu_metin(KargoDurumu durum);
const char *oncelik_metin(OncelikSeviyesi oncelik);

/* Hatalara dayanikli kullanici girdi okuma fonksiyonlari. */
int guvenli_tam_sayi_oku(const char *mesaj, int min_deger, int max_deger);
double guvenli_ondalik_oku(const char *mesaj, double min_deger, double max_deger);
void guvenli_metin_oku(const char *mesaj, char *tampon, size_t boyut);

#endif /* ORTAK_H */
