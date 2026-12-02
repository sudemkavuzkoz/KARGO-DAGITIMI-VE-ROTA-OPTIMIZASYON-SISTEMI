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
                          Trie *alici_trie,
                          Trie *sehir_trie,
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
        } else if (tip == KARGO_TIP_KIRILABILIR) {
            double hassasiyet = (alan_sayisi >= 11) ? strtod(alanlar[10], NULL) : 3.0;
            int ozel_kasa = (alan_sayisi >= 12) ? (int)strtol(alanlar[11], NULL, 10) : 0;
            kargo = kirilabilir_kargo_olustur(alanlar[0], alanlar[2], alanlar[3],
                                              alanlar[4], alanlar[5], agirlik, mesafe,
                                              oncelik, durum, sira, hassasiyet, ozel_kasa);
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
                    heap_ekle_hizli(oncelik_kuyrugu, kargo);
                }
                if (alici_trie != NULL) {
                    trie_ekle(alici_trie, kargo->alici, kargo);
                }
                if (sehir_trie != NULL) {
                    trie_ekle(sehir_trie, kargo->hedef_sehir, kargo);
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

int dosya_rotalari_kaydet(const char *dosya_yolu, const SehirGrafi *graf) {
    FILE *fp;
    SehirDugumu *s;
    int yazilan = 0;

    if (dosya_yolu == NULL || graf == NULL) {
        return -1;
    }

    fp = fopen(dosya_yolu, "w");
    if (fp == NULL) {
        printf("[UYARI] '%s' rota dosyasina yazilamadi.\n", dosya_yolu);
        return -1;
    }

    fprintf(fp, "KaynakSehir,HedefSehir,MesafeKm,CiftYonlu\n");
    s = graf->sehir_basi;
    while (s != NULL) {
        Kenar *k = s->komsu_basi;
        while (k != NULL) {
            Kenar *ters = graf_rota_ara(graf, k->hedef->ad, s->ad);
            int simetrik = (ters != NULL &&
                            (ters->mesafe_km - k->mesafe_km) < 0.001 &&
                            (k->mesafe_km - ters->mesafe_km) < 0.001);

            if (!simetrik || s->id < k->hedef->id) {
                fprintf(fp, "%s,%s,%.2f,%d\n",
                        s->ad, k->hedef->ad, k->mesafe_km, simetrik ? 1 : 0);
                yazilan++;
            }
            k = k->sonraki;
        }
        s = s->sonraki;
    }

    fclose(fp);
    return yazilan;
}

int dosya_kargolari_kaydet(const char *dosya_yolu, const BagliListe *liste) {
    FILE *fp;
    ListeDugum *gecici;
    char satir[512];
    int yazilan = 0;

    if (dosya_yolu == NULL || liste == NULL) {
        return -1;
    }

    fp = fopen(dosya_yolu, "w");
    if (fp == NULL) {
        printf("[UYARI] '%s' kargo dosyasina yazilamadi.\n", dosya_yolu);
        return -1;
    }

    fprintf(fp, "TakipNo,Tip,Gonderici,Alici,KaynakSehir,HedefSehir,"
                "AgirlikKg,MesafeKm,Oncelik,Durum,EkAlan1,EkAlan2\n");

    gecici = liste->bas;
    while (gecici != NULL) {
        if (arayuz_csv_olustur(kargo_rapor_arayuzu(gecici->veri), satir, sizeof(satir))) {
            fprintf(fp, "%s\n", satir);
            yazilan++;
        }
        gecici = gecici->sonraki;
    }

    fclose(fp);
    return yazilan;
}

int dosya_sentetik_kargo_csv_uret(const char *dosya_yolu, const SehirGrafi *graf, size_t adet) {
    static const char *SEHIRLER[] = {
        "Istanbul", "Ankara", "Izmir", "Bursa", "Antalya",
        "Konya", "Adana", "Eskisehir", "Kayseri", "Gaziantep", "Samsun"
    };
    static const char *ADLAR[] = {
        "Ahmet", "Ayse", "Mehmet", "Elif", "Zeynep", "Burak",
        "Emre", "Ece", "Kaan", "Berk", "Yusuf", "Hakan",
        "Oguz", "Tarik", "Selin", "Deniz", "Mert", "Irem", "Melis", "Derya"
    };
    static const char *SOYADLAR[] = {
        "Yilmaz", "Kaya", "Demir", "Celik", "Sahin", "Aydin",
        "Arslan", "Kilic", "Kara", "Kurt", "Polat", "Acar",
        "Ozdemir", "Guler", "Dogan", "Yildiz", "Koc", "Cetin"
    };
    FILE *fp;
    unsigned long rng = 13572468UL;
    size_t i;

    if (dosya_yolu == NULL || adet == 0) {
        return -1;
    }

    fp = fopen(dosya_yolu, "w");
    if (fp == NULL) {
        return -1;
    }

    fprintf(fp, "TakipNo,Tip,Gonderici,Alici,KaynakSehir,HedefSehir,"
                "AgirlikKg,MesafeKm,Oncelik,Durum,EkAlan1,EkAlan2\n");

    for (i = 0; i < adet; i++) {
        const char *kaynak;
        const char *hedef;
        double mesafe = 320.0;
        int tip;
        int oncelik;
        int durum;
        double agirlik;
        unsigned long r1, r2, r3;

        rng = (rng * 1664525UL + 1013904223UL) & 0xFFFFFFFFUL;
        r1 = rng;
        rng = (rng * 1664525UL + 1013904223UL) & 0xFFFFFFFFUL;
        r2 = rng;
        rng = (rng * 1664525UL + 1013904223UL) & 0xFFFFFFFFUL;
        r3 = rng;

        kaynak = SEHIRLER[r1 % 11];
        hedef = SEHIRLER[(r1 + 1 + (r2 % 10)) % 11];
        if (graf != NULL) {
            RotaSonucu rs;
            if (graf_dijkstra_en_kisa_yol(graf, kaynak, hedef, &rs)) {
                mesafe = rs.toplam_mesafe_km;
                graf_rota_sonucu_temizle(&rs);
            }
        } else {
            mesafe = 150.0 + (double)(r3 % 700);
        }

        tip = (int)(r1 % 3);
        oncelik = 1 + (int)(r2 % 3);
        durum = (r3 % 10 < 7) ? 0 : (int)(1 + (r3 % 2));
        agirlik = 0.5 + (double)(r2 % 280) / 10.0;

        if (tip == KARGO_TIP_STANDART) {
            fprintf(fp, "TRK%05zu,0,%s %s,%s %s,%s,%s,%.2f,%.2f,%d,%d,%d,0\n",
                    10001 + i,
                    ADLAR[r1 % 20], SOYADLAR[r2 % 18],
                    ADLAR[r2 % 20], SOYADLAR[r3 % 18],
                    kaynak, hedef, agirlik, mesafe, oncelik, durum, (int)(r3 % 2));
        } else if (tip == KARGO_TIP_EKSPRES) {
            double hiz = 1.4 + (double)(r1 % 12) * 0.1;
            int garanti = 10 + (int)(r2 % 3) * 6;
            fprintf(fp, "TRK%05zu,1,%s %s,%s %s,%s,%s,%.2f,%.2f,%d,%d,%.2f,%d\n",
                    10001 + i,
                    ADLAR[r1 % 20], SOYADLAR[r2 % 18],
                    ADLAR[r2 % 20], SOYADLAR[r3 % 18],
                    kaynak, hedef, agirlik, mesafe, oncelik, durum, hiz, garanti);
        } else {
            double hassasiyet = 1.5 + (double)(r2 % 8) * 0.5;
            int kasa = (int)(r1 % 2);
            fprintf(fp, "TRK%05zu,2,%s %s,%s %s,%s,%s,%.2f,%.2f,%d,%d,%.2f,%d\n",
                    10001 + i,
                    ADLAR[r1 % 20], SOYADLAR[r2 % 18],
                    ADLAR[r2 % 20], SOYADLAR[r3 % 18],
                    kaynak, hedef, agirlik, mesafe, oncelik, durum, hassasiyet, kasa);
        }
    }

    fclose(fp);
    return (int)adet;
}
