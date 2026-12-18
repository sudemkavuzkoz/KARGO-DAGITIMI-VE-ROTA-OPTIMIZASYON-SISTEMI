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

void metin_turkce_katla(const char *girdi, char *cikti, size_t boyut) {
    size_t i = 0;
    size_t j = 0;

    if (cikti == NULL || boyut == 0) {
        return;
    }
    if (girdi == NULL) {
        cikti[0] = '\0';
        return;
    }

    while (girdi[i] != '\0' && j + 1 < boyut) {
        unsigned char c = (unsigned char)girdi[i];
        unsigned char next = (unsigned char)girdi[i + 1];

        /* UTF-8 Turkce karakterleri ASCII esdegerine katla */
        if (c == 0xC3 && next != '\0') {
            if (next == 0x87 || next == 0xA7) { cikti[j++] = 'c'; i += 2; continue; }
            if (next == 0x96 || next == 0xB6) { cikti[j++] = 'o'; i += 2; continue; }
            if (next == 0x9C || next == 0xBC) { cikti[j++] = 'u'; i += 2; continue; }
        } else if (c == 0xC4 && next != '\0') {
            if (next == 0x9E || next == 0x9F) { cikti[j++] = 'g'; i += 2; continue; }
            if (next == 0xB0 || next == 0xB1) { cikti[j++] = 'i'; i += 2; continue; }
        } else if (c == 0xC5 && next != '\0') {
            if (next == 0x9E || next == 0x9F) { cikti[j++] = 's'; i += 2; continue; }
        }

        cikti[j++] = (char)tolower(c);
        i++;
    }
    cikti[j] = '\0';
}

int metin_esit_turkce_duyarsiz(const char *a, const char *b) {
    char na[256];
    char nb[256];

    if (a == NULL || b == NULL) {
        return a == b;
    }
    metin_turkce_katla(a, na, sizeof(na));
    metin_turkce_katla(b, nb, sizeof(nb));
    return strcmp(na, nb) == 0;
}

int metin_icerir_turkce_duyarsiz(const char *metin, const char *aranan) {
    char nm[256];
    char na[256];

    if (metin == NULL || aranan == NULL) {
        return 0;
    }
    if (aranan[0] == '\0') {
        return 1;
    }
    metin_turkce_katla(metin, nm, sizeof(nm));
    metin_turkce_katla(aranan, na, sizeof(na));
    if (na[0] == '\0') {
        return 1;
    }
    return strstr(nm, na) != NULL;
}

void metin_bosluk_kirp(char *metin) {
    size_t bas = 0;
    size_t len;

    if (metin == NULL) {
        return;
    }
    while (metin[bas] != '\0' && isspace((unsigned char)metin[bas])) {
        bas++;
    }
    if (bas > 0) {
        memmove(metin, metin + bas, strlen(metin + bas) + 1);
    }
    len = strlen(metin);
    while (len > 0 && isspace((unsigned char)metin[len - 1])) {
        metin[len - 1] = '\0';
        len--;
    }
}

void metin_virgul_temizle(char *metin) {
    size_t i;
    if (metin == NULL) {
        return;
    }
    for (i = 0; metin[i] != '\0'; i++) {
        if (metin[i] == ',') {
            metin[i] = ' ';
        }
    }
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
        metin_bosluk_kirp(gecici);
        if (gecici[0] == '\0') {
            printf("[HATA] Bu alan bos birakilamaz. Lutfen tekrar girin.\n");
            continue;
        }

        guvenli_strncpy(tampon, gecici, boyut);
        metin_bosluk_kirp(tampon);
        metin_virgul_temizle(tampon);
        return;
    }
}
