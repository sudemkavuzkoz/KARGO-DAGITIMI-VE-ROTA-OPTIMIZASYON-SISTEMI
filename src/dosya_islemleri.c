#include "dosya_islemleri.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int csv_satir_ayir(char *satir, char *alanlar[], int max_alan) {
    int sayac = 0;
    char *p = satir;

    if (satir == NULL || max_alan <= 0) {
        return 0;
    }

    alanlar[sayac++] = p;
    while (*p != '\0') {
        if (*p == ',') {
            *p = '\0';
            if (sayac < max_alan) {
                alanlar[sayac++] = p + 1;
            } else {
                break;
            }
        }
        p++;
    }
    return sayac;
}

int dosya_rotalari_yukle(const char *dosya_yolu, SehirGrafi *graf) {
    FILE *fp;
    char satir[512];
    char *alanlar[6];
    int yuklenen = 0;

    if (dosya_yolu == NULL || graf == NULL) {
        return -1;
    }

    fp = fopen(dosya_yolu, "r");
    if (fp == NULL) {
        printf("[UYARI] '%s' rota dosyasi bulunamadi. Bos dagitim agi ile devam ediliyor.\n",
               dosya_yolu);
        return -1;
    }

    while (fgets(satir, sizeof(satir), fp) != NULL) {
        int alan_sayisi;
        double mesafe;
        int cift_yonlu;

        satir_sonu_temizle(satir);
        if (satir[0] == '\0' || satir[0] == '#') {
            continue;
        }
        if (strncmp(satir, "KaynakSehir,", 12) == 0) {
            continue;
        }

        alan_sayisi = csv_satir_ayir(satir, alanlar, 6);
        if (alan_sayisi < 3) {
            continue;
        }

        mesafe = strtod(alanlar[2], NULL);
        cift_yonlu = (alan_sayisi >= 4) ? (int)strtol(alanlar[3], NULL, 10) : 1;
        if (mesafe > 0.0) {
            if (graf_rota_ekle(graf, alanlar[0], alanlar[1], mesafe, cift_yonlu)) {
                yuklenen++;
            }
        }
    }

    fclose(fp);
    return yuklenen;
}

int dosya_kargolari_yukle(const char *dosya_yolu,
                          BagliListe *liste,
                          HashTablosu *hash_tablosu,
                          OncelikKuyrugu *oncelik_kuyrugu,
                          unsigned long *sonraki_sira) {
    FILE *fp;
    char satir[1024];
    char *alanlar[14];
    int yuklenen = 0;

    if (dosya_yolu == NULL || liste == NULL || hash_tablosu == NULL || oncelik_kuyrugu == NULL) {
        return -1;
    }

    fp = fopen(dosya_yolu, "r");
    if (fp == NULL) {
        printf("[UYARI] '%s' kargo dosyasi bulunamadi. Bos kargo listesi ile devam ediliyor.\n",
               dosya_yolu);
        return -1;
    }

    while (fgets(satir, sizeof(satir), fp) != NULL) {
        int alan_sayisi;
        KargoTipi tip;
        double agirlik;
        double mesafe;
        OncelikSeviyesi oncelik;
        KargoDurumu durum;
        unsigned long sira;
        Kargo *kargo = NULL;

        satir_sonu_temizle(satir);
        if (satir[0] == '\0' || satir[0] == '#') {
            continue;
        }
        if (strncmp(satir, "TakipNo,", 8) == 0) {
            continue;
        }

        alan_sayisi = csv_satir_ayir(satir, alanlar, 14);
        if (alan_sayisi < 10) {
            continue;
        }

        if (hash_ara(hash_tablosu, alanlar[0]) != NULL) {
            continue;
        }

        tip = (KargoTipi)strtol(alanlar[1], NULL, 10);
        agirlik = strtod(alanlar[6], NULL);
        mesafe = strtod(alanlar[7], NULL);
        oncelik = (OncelikSeviyesi)strtol(alanlar[8], NULL, 10);
        durum = (KargoDurumu)strtol(alanlar[9], NULL, 10);

        if (oncelik < ONCELIK_ACIL || oncelik > ONCELIK_NORMAL) {
            oncelik = ONCELIK_NORMAL;
        }
        if (durum < DURUM_BEKLEMEDE || durum > DURUM_IPTAL) {
            durum = DURUM_BEKLEMEDE;
        }

        sira = (sonraki_sira != NULL) ? (*sonraki_sira)++ : (unsigned long)(yuklenen + 1);

        if (tip == KARGO_TIP_EKSPRES) {
            double hiz = (alan_sayisi >= 11) ? strtod(alanlar[10], NULL) : 1.5;
            int garanti = (alan_sayisi >= 12) ? (int)strtol(alanlar[11], NULL, 10) : 24;
            kargo = ekspres_kargo_olustur(alanlar[0], alanlar[2], alanlar[3],
                                          alanlar[4], alanlar[5], agirlik, mesafe,
                                          oncelik, durum, sira, hiz, garanti);
        } else {
            int sigortali = (alan_sayisi >= 11) ? (int)strtol(alanlar[10], NULL, 10) : 0;
            kargo = standart_kargo_olustur(alanlar[0], alanlar[2], alanlar[3],
                                           alanlar[4], alanlar[5], agirlik, mesafe,
                                           oncelik, durum, sira, sigortali);
        }

        if (kargo != NULL) {
            if (bagli_liste_ekle_sona(liste, kargo)) {
                hash_ekle(hash_tablosu, kargo);
                if (durum == DURUM_BEKLEMEDE) {
                    heap_ekle(oncelik_kuyrugu, kargo);
                }
                yuklenen++;
            } else {
                kargo_yok_et(kargo);
            }
        }
    }

    fclose(fp);
    return yuklenen;
}
