#include "ortak.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

void konsol_utf8_ayarla(void) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
}

char *guvenli_strdup(const char *kaynak) {
    size_t uzunluk;
    char *kopya;

    if (kaynak == NULL) {
        return NULL;
    }

    uzunluk = strlen(kaynak) + 1;
    kopya = (char *)malloc(uzunluk);
    if (kopya != NULL) {
        memcpy(kopya, kaynak, uzunluk);
    }
    return kopya;
}

void guvenli_strncpy(char *hedef, const char *kaynak, size_t boyut) {
    if (hedef == NULL || boyut == 0) {
        return;
    }
    if (kaynak == NULL) {
        hedef[0] = '\0';
        return;
    }
    strncpy(hedef, kaynak, boyut - 1);
    hedef[boyut - 1] = '\0';
}

int metin_esit_duyarsiz(const char *a, const char *b) {
    unsigned char ca;
    unsigned char cb;

    if (a == NULL || b == NULL) {
        return a == b;
    }

    while (*a != '\0' && *b != '\0') {
        ca = (unsigned char)tolower((unsigned char)*a);
        cb = (unsigned char)tolower((unsigned char)*b);
        if (ca != cb) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

void satir_sonu_temizle(char *metin) {
    size_t len;

    if (metin == NULL) {
        return;
    }
    if ((unsigned char)metin[0] == 0xEF &&
        (unsigned char)metin[1] == 0xBB &&
        (unsigned char)metin[2] == 0xBF) {
        memmove(metin, metin + 3, strlen(metin + 3) + 1);
    }
    len = strlen(metin);
    while (len > 0 && (metin[len - 1] == '\n' || metin[len - 1] == '\r')) {
        metin[len - 1] = '\0';
        len--;
    }
}

const char *kargo_durumu_metin(KargoDurumu durum) {
    switch (durum) {
        case DURUM_BEKLEMEDE:     return "Beklemede";
        case DURUM_DAGITIMDA:     return "Dagitimda";
        case DURUM_TESLIM_EDILDI: return "Teslim Edildi";
        case DURUM_IPTAL:         return "Iptal";
        default:                  return "Bilinmiyor";
    }
}

const char *oncelik_metin(OncelikSeviyesi oncelik) {
    switch (oncelik) {
        case ONCELIK_ACIL:   return "Acil (1)";
        case ONCELIK_YUKSEK: return "Yuksek (2)";
        case ONCELIK_NORMAL: return "Normal (3)";
        default:             return "Tanimsiz";
    }
}

int guvenli_tam_sayi_oku(const char *mesaj, int min_deger, int max_deger) {
    char tampon[128];
    char *son;
    long deger;

    for (;;) {
        if (mesaj != NULL) {
            printf("%s", mesaj);
        }
        if (fgets(tampon, sizeof(tampon), stdin) == NULL) {
            return min_deger;
        }
        satir_sonu_temizle(tampon);

        if (tampon[0] == '\0') {
            printf("[HATA] Bos giris yapilamaz. Lutfen %d ile %d arasinda bir sayi girin.\n",
                   min_deger, max_deger);
            continue;
        }

        errno = 0;
        deger = strtol(tampon, &son, 10);
        while (*son != '\0' && isspace((unsigned char)*son)) {
            son++;
        }

        if (errno != 0 || *son != '\0' || deger < min_deger || deger > max_deger) {
            printf("[HATA] Gecersiz deger. Lutfen %d ile %d arasinda bir tam sayi girin.\n",
                   min_deger, max_deger);
            continue;
        }
        return (int)deger;
    }
}

double guvenli_ondalik_oku(const char *mesaj, double min_deger, double max_deger) {
    char tampon[128];
    char *son;
    double deger;

    for (;;) {
        if (mesaj != NULL) {
            printf("%s", mesaj);
        }
        if (fgets(tampon, sizeof(tampon), stdin) == NULL) {
            return min_deger;
        }
        satir_sonu_temizle(tampon);

        if (tampon[0] == '\0') {
            printf("[HATA] Bos giris yapilamaz. Lutfen %.2f - %.2f araliginda deger girin.\n",
                   min_deger, max_deger);
            continue;
        }

        errno = 0;
        deger = strtod(tampon, &son);
        while (*son != '\0' && isspace((unsigned char)*son)) {
            son++;
        }

        if (errno != 0 || *son != '\0' || deger < min_deger || deger > max_deger) {
            printf("[HATA] Gecersiz sayi. Lutfen %.2f ile %.2f arasinda bir deger girin.\n",
                   min_deger, max_deger);
            continue;
        }
        return deger;
    }
}

void guvenli_metin_oku(const char *mesaj, char *tampon, size_t boyut) {
    char gecici[512];
    size_t i;

    if (tampon == NULL || boyut == 0) {
        return;
    }

    for (;;) {
        if (mesaj != NULL) {
            printf("%s", mesaj);
        }
        if (fgets(gecici, sizeof(gecici), stdin) == NULL) {
            tampon[0] = '\0';
            return;
        }
        satir_sonu_temizle(gecici);

        /* Bastaki ve sondaki bosluklari kirp, CSV bozulmamasi icin ',' temizle */
        i = 0;
        while (gecici[i] != '\0' && isspace((unsigned char)gecici[i])) {
            i++;
        }
        if (gecici[i] == '\0') {
            printf("[HATA] Bu alan bos birakilamaz. Lutfen tekrar girin.\n");
            continue;
        }

        guvenli_strncpy(tampon, gecici + i, boyut);
        {
            size_t len = strlen(tampon);
            while (len > 0 && isspace((unsigned char)tampon[len - 1])) {
                tampon[len - 1] = '\0';
                len--;
            }
        }
        for (i = 0; tampon[i] != '\0'; i++) {
            if (tampon[i] == ',') {
                tampon[i] = ' ';
            }
        }
        return;
    }
}
