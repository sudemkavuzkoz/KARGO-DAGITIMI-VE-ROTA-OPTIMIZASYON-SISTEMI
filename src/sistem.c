#include "sistem.h"

#include <stdio.h>
#include <stdlib.h>

static void otomatik_takip_no_uret(KargoSistemi *sys, char *tampon, size_t boyut) {
    unsigned long no = sys->kargo_listesi->boyut + 1001;
    do {
        snprintf(tampon, boyut, "TRK%05lu", no);
        no++;
    } while (hash_ara(sys->hash_tablosu, tampon) != NULL);
}

static void menu_kargo_ekle(KargoSistemi *sys) {
    char takip_no[24];
    char gonderici[64];
    char alici[64];
    char kaynak[48];
    char hedef[48];
    double agirlik;
    double mesafe;
    int tip_secim;
    int oncelik_secim;
    OncelikSeviyesi oncelik;
    Kenar *dogrudan_rota;
    Kargo *yeni = NULL;

    printf("\n--- YENI KARGO EKLE ---\n");
    guvenli_metin_oku("Takip No (Otomatik icin 'OTO' yazin): ", takip_no, sizeof(takip_no));
    if (metin_esit_duyarsiz(takip_no, "OTO")) {
        otomatik_takip_no_uret(sys, takip_no, sizeof(takip_no));
        printf("[BILGI] Olusturulan Takip No: %s\n", takip_no);
    } else if (hash_ara(sys->hash_tablosu, takip_no) != NULL) {
        printf("[HATA] '%s' takip numarali bir kargo zaten kayitli.\n", takip_no);
        return;
    }

    tip_secim = guvenli_tam_sayi_oku("Kargo Tipi (1: Standart, 2: Ekspres): ", 1, 2);
    guvenli_metin_oku("Gonderici Adi Soyadi: ", gonderici, sizeof(gonderici));
    guvenli_metin_oku("Alici Adi Soyadi    : ", alici, sizeof(alici));
    guvenli_metin_oku("Kaynak Sehir        : ", kaynak, sizeof(kaynak));
    guvenli_metin_oku("Hedef Sehir         : ", hedef, sizeof(hedef));
    agirlik = guvenli_ondalik_oku("Agirlik (kg)        : ", 0.1, 10000.0);
    oncelik_secim = guvenli_tam_sayi_oku(
        "Oncelik (1: Acil, 2: Yuksek, 3: Normal): ", 1, 3);
    oncelik = (OncelikSeviyesi)oncelik_secim;

    dogrudan_rota = graf_rota_ara(sys->graf, kaynak, hedef);
    if (dogrudan_rota != NULL) {
        mesafe = dogrudan_rota->mesafe_km;
        printf("[BILGI] Dogrudan graf kenarindan mesafe alindi: %.1f km\n", mesafe);
    } else {
        printf("[BILGI] Cok durakli rota optimizasyonu (Dijkstra) Final surumde eklenecektir.\n");
        mesafe = guvenli_ondalik_oku("Tahmini mesafeyi (km) girin: ", 1.0, 20000.0);
    }

    if (tip_secim == 1) {
        int sigorta = guvenli_tam_sayi_oku("Sigortali mi? (1: Evet, 0: Hayir): ", 0, 1);
        yeni = standart_kargo_olustur(takip_no, gonderici, alici, kaynak, hedef,
                                      agirlik, mesafe, oncelik, DURUM_BEKLEMEDE,
                                      sys->sonraki_kayit_sirasi++, sigorta);
    } else {
        double hiz = guvenli_ondalik_oku("Hiz Katsayisi (1.2 - 3.0): ", 1.2, 3.0);
        int garanti = guvenli_tam_sayi_oku("Maksimum Teslimat Garantisi (saat): ", 4, 72);
        yeni = ekspres_kargo_olustur(takip_no, gonderici, alici, kaynak, hedef,
                                     agirlik, mesafe, oncelik, DURUM_BEKLEMEDE,
                                     sys->sonraki_kayit_sirasi++, hiz, garanti);
    }

    if (yeni == NULL) {
        printf("[HATA] Bellek yetersiz, kargo olusturulamadi.\n");
        return;
    }

    if (!bagli_liste_ekle_sona(sys->kargo_listesi, yeni)) {
        kargo_yok_et(yeni);
        printf("[HATA] Kargo listeye eklenemedi.\n");
        return;
    }

    hash_ekle(sys->hash_tablosu, yeni);
    heap_ekle(sys->oncelik_kuyrugu, yeni);

    printf("[BASARILI] Kargo tum temel veri yapilarina (Liste, Hash, Min-Heap) eklendi.\n");
    arayuz_detayli_yazdir(kargo_rapor_arayuzu(yeni));
}

static void menu_kargo_ara(const KargoSistemi *sys) {
    char takip_no[24];
    Kargo *bulunan;

    printf("\n--- KARGO ARAMA (HASH TABLOSU O(1)) ---\n");
    guvenli_metin_oku("Aranacak Takip No: ", takip_no, sizeof(takip_no));

    bulunan = hash_ara(sys->hash_tablosu, takip_no);
    if (bulunan == NULL) {
        printf("[BILGI] '%s' takip numarali kargo bulunamadi.\n", takip_no);
        return;
    }

    arayuz_detayli_yazdir(kargo_rapor_arayuzu(bulunan));
}

static void menu_kargo_sil(KargoSistemi *sys) {
    char takip_no[24];

    printf("\n--- KARGO SILME ---\n");
    guvenli_metin_oku("Silinecek Takip No: ", takip_no, sizeof(takip_no));

    if (hash_ara(sys->hash_tablosu, takip_no) == NULL) {
        printf("[BILGI] '%s' takip numarali kargo sistemde bulunamadi.\n", takip_no);
        return;
    }

    hash_sil(sys->hash_tablosu, takip_no);
    heap_sil(sys->oncelik_kuyrugu, takip_no);
    bagli_liste_sil(sys->kargo_listesi, takip_no, 1);

    printf("[BASARILI] '%s' takip numarali kargo tum veri yapilarindan silindi ve bellegi iade edildi.\n",
           takip_no);
}

static void menu_kargolari_listele(const KargoSistemi *sys) {
    int alt_secim;
    int limit;

    printf("\n--- KARGO LISTELEME (BAGLI LISTE) ---\n");
    printf("1. Tum Kargolar\n");
    printf("2. Yalnizca Beklemede Olanlar\n");
    printf("3. Yalnizca Dagitimda Olanlar\n");
    printf("4. Yalnizca Teslim Edilenler\n");
    alt_secim = guvenli_tam_sayi_oku("Seciminiz: ", 1, 4);
    limit = guvenli_tam_sayi_oku("Gosterilecek maksimum kayit sayisi (0 = Tumu): ", 0, 10000);

    if (alt_secim == 1) {
        bagli_liste_yazdir(sys->kargo_listesi, (size_t)limit);
    } else if (alt_secim == 2) {
        bagli_liste_duruma_gore_yazdir(sys->kargo_listesi, DURUM_BEKLEMEDE, (size_t)limit);
    } else if (alt_secim == 3) {
        bagli_liste_duruma_gore_yazdir(sys->kargo_listesi, DURUM_DAGITIMDA, (size_t)limit);
    } else {
        bagli_liste_duruma_gore_yazdir(sys->kargo_listesi, DURUM_TESLIM_EDILDI, (size_t)limit);
    }
}

static void menu_oncelikli_dagitim(KargoSistemi *sys) {
    int secim;

    for (;;) {
        printf("\n--- ONCELIKLI KARGO KUYRUGU (MIN-HEAP) ---\n");
        printf("1. En Oncelikli Kargoyu Gor (Peek)\n");
        printf("2. En Oncelikli Kargoyu Dagitima Cikar (Extract-Min)\n");
        printf("3. Kuyruktaki Kargolari Goruntule\n");
        printf("4. Takip No ile Kuyrukta Ara\n");
        printf("5. Min-Heap Agacini Ekrana Ciz (Gorsellestirme)\n");
        printf("0. Ana Menuye Don\n");

        secim = guvenli_tam_sayi_oku("Seciminiz: ", 0, 5);
        if (secim == 0) {
            return;
        } else if (secim == 1) {
            Kargo *en_oncelikli = heap_en_oncelikli_gor(sys->oncelik_kuyrugu);
            if (en_oncelikli == NULL) {
                printf("[BILGI] Bekleyen oncelikli kargo yok.\n");
            } else {
                printf("[MIN-HEAP TEPE ELEMANI]\n");
                arayuz_detayli_yazdir(kargo_rapor_arayuzu(en_oncelikli));
            }
        } else if (secim == 2) {
            Kargo *cikarilan = heap_en_oncelikli_cikar(sys->oncelik_kuyrugu);
            if (cikarilan == NULL) {
                printf("[BILGI] Oncelik kuyrugu bos.\n");
            } else {
                cikarilan->durum = DURUM_DAGITIMDA;
                printf("[DAGITIMA CIKARILDI]\n");
                arayuz_detayli_yazdir(kargo_rapor_arayuzu(cikarilan));
            }
        } else if (secim == 3) {
            int limit = guvenli_tam_sayi_oku("Kac eleman gosterilsin (0 = Tumu): ", 0, 1000);
            heap_yazdir(sys->oncelik_kuyrugu, (size_t)limit);
        } else if (secim == 4) {
            char takip_no[24];
            Kargo *k;
            guvenli_metin_oku("Kuyrukta aranacak Takip No: ", takip_no, sizeof(takip_no));
            k = heap_ara(sys->oncelik_kuyrugu, takip_no);
            if (k != NULL) {
                printf("[BULUNDU] Kargo kuyrukta bekliyor:\n");
                arayuz_detayli_yazdir(kargo_rapor_arayuzu(k));
            } else {
                printf("[BILGI] Kargo oncelik kuyrugunda bulunamadi.\n");
            }
        } else if (secim == 5) {
            heap_agac_gorsellestir(sys->oncelik_kuyrugu, 3);
        }
    }
}

static void menu_graf_yonetimi(KargoSistemi *sys) {
    int secim;

    for (;;) {
        printf("\n--- SEHIR VE ROTA AG YONETIMI (GRAF) ---\n");
        printf("1. Yeni Sehir (Dugum) Ekle\n");
        printf("2. Sehir Sil\n");
        printf("3. Sehirler Arasi Rota (Kenar) Ekle\n");
        printf("4. Rota Ara\n");
        printf("5. Rota Sil\n");
        printf("6. Tum Dagitim Agini Listele (IRaporlanabilir)\n");
        printf("0. Ana Menuye Don\n");

        secim = guvenli_tam_sayi_oku("Seciminiz: ", 0, 6);
        if (secim == 0) {
            return;
        } else if (secim == 1) {
            char sehir[48];
            guvenli_metin_oku("Eklenecek Sehir Adi: ", sehir, sizeof(sehir));
            if (graf_sehir_ara(sys->graf, sehir) != NULL) {
                printf("[BILGI] '%s' sehri agda zaten mevcut.\n", sehir);
            } else if (graf_sehir_ekle(sys->graf, sehir) != NULL) {
                printf("[BASARILI] '%s' sehri grafa eklendi.\n", sehir);
            }
        } else if (secim == 2) {
            char sehir[48];
            guvenli_metin_oku("Silinecek Sehir Adi: ", sehir, sizeof(sehir));
            if (graf_sehir_sil(sys->graf, sehir)) {
                printf("[BASARILI] '%s' ve tum baglantilari silindi.\n", sehir);
            } else {
                printf("[BILGI] '%s' sehri bulunamadi.\n", sehir);
            }
        } else if (secim == 3) {
            char s1[48];
            char s2[48];
            double mesafe;
            int cift;
            guvenli_metin_oku("Baslangic Sehri: ", s1, sizeof(s1));
            guvenli_metin_oku("Varis Sehri    : ", s2, sizeof(s2));
            mesafe = guvenli_ondalik_oku("Mesafe (km)    : ", 1.0, 20000.0);
            cift = guvenli_tam_sayi_oku("Cift yonlu mu? (1: Evet, 0: Hayir): ", 0, 1);
            if (graf_rota_ekle(sys->graf, s1, s2, mesafe, cift)) {
                printf("[BASARILI] Rota eklendi/guncellendi.\n");
            } else {
                printf("[HATA] Rota eklenemedi (ayni sehir veya gecersiz mesafe).\n");
            }
        } else if (secim == 4) {
            char s1[48];
            char s2[48];
            Kenar *k;
            guvenli_metin_oku("Baslangic Sehri: ", s1, sizeof(s1));
            guvenli_metin_oku("Varis Sehri    : ", s2, sizeof(s2));
            k = graf_rota_ara(sys->graf, s1, s2);
            if (k != NULL) {
                printf("[BULUNDU] %s -> %s dogrudan baglanti mesafesi: %.1f km\n",
                       s1, s2, k->mesafe_km);
            } else {
                printf("[BILGI] Dogrudan baglanti bulunamadi.\n");
            }
        } else if (secim == 5) {
            char s1[48];
            char s2[48];
            int cift;
            guvenli_metin_oku("Baslangic Sehri: ", s1, sizeof(s1));
            guvenli_metin_oku("Varis Sehri    : ", s2, sizeof(s2));
            cift = guvenli_tam_sayi_oku("Cift yonlu silinsin mi? (1: Evet, 0: Hayir): ", 0, 1);
            if (graf_rota_sil(sys->graf, s1, s2, cift)) {
                printf("[BASARILI] Rota silindi.\n");
            } else {
                printf("[BILGI] Belirtilen rota bulunamadi.\n");
            }
        } else if (secim == 6) {
            arayuz_detayli_yazdir(graf_rapor_arayuzu(sys->graf));
        }
    }
}

static void menu_istatistik_ve_rapor(const KargoSistemi *sys) {
    ListeDugum *gecici;
    double toplam_ucret = 0.0;
    size_t standart_say = 0;
    size_t ekspres_say = 0;

    printf("\n=== ARA SURUM ISTATISTIKLERI VE POLIMORFIK RAPOR ===\n");
    arayuz_ozet_yazdir(graf_rapor_arayuzu(sys->graf));
    hash_istatistik_yazdir(sys->hash_tablosu);
    printf("  [Min-Heap Kuyruk] Bekleyen Oncelikli Kargo: %zu (Kapasite: %zu)\n",
           sys->oncelik_kuyrugu->boyut, sys->oncelik_kuyrugu->kapasite);
    printf("  [Bagli Liste]     Toplam Kargo Kaydi     : %zu\n",
           sys->kargo_listesi->boyut);

    gecici = sys->kargo_listesi->bas;
    while (gecici != NULL) {
        const Kargo *k = gecici->veri;
        toplam_ucret += kargo_ucret_hesapla(k);
        if (k->tip == KARGO_TIP_STANDART) standart_say++;
        else if (k->tip == KARGO_TIP_EKSPRES) ekspres_say++;
        gecici = gecici->sonraki;
    }

    printf("  [Polimorfik Dagilim] Standart: %zu | Ekspres: %zu | Toplam Tutar: %.2f TL\n",
           standart_say, ekspres_say, toplam_ucret);

    hash_kova_gorsellestir(sys->hash_tablosu, 5);
    heap_agac_gorsellestir(sys->oncelik_kuyrugu, 2);
}

KargoSistemi *sistem_olustur(const char *rota_dosyasi, const char *kargo_dosyasi) {
    KargoSistemi *sys = (KargoSistemi *)malloc(sizeof(KargoSistemi));
    int yuklenen_rota;
    int yuklenen_kargo;

    if (sys == NULL) {
        return NULL;
    }

    sys->kargo_listesi = bagli_liste_olustur();
    sys->hash_tablosu = hash_olustur(101);
    sys->oncelik_kuyrugu = heap_olustur(32);
    sys->graf = graf_olustur();
    sys->sonraki_kayit_sirasi = 1;

    if (sys->kargo_listesi == NULL || sys->hash_tablosu == NULL ||
        sys->oncelik_kuyrugu == NULL || sys->graf == NULL) {
        sistem_yok_et(sys);
        return NULL;
    }

    guvenli_strncpy(sys->rota_dosyasi,
                    rota_dosyasi != NULL ? rota_dosyasi : VARSAYILAN_ROTA_DOSYASI,
                    sizeof(sys->rota_dosyasi));
    guvenli_strncpy(sys->kargo_dosyasi,
                    kargo_dosyasi != NULL ? kargo_dosyasi : VARSAYILAN_KARGO_DOSYASI,
                    sizeof(sys->kargo_dosyasi));

    yuklenen_rota = dosya_rotalari_yukle(sys->rota_dosyasi, sys->graf);
    yuklenen_kargo = dosya_kargolari_yukle(sys->kargo_dosyasi,
                                           sys->kargo_listesi,
                                           sys->hash_tablosu,
                                           sys->oncelik_kuyrugu,
                                           &sys->sonraki_kayit_sirasi);

    printf("[ARA SURUM v0.5 BASLATILDI] Sehirler: %zu | Rotalar: %d | Kargolar: %d\n",
           sys->graf->sehir_sayisi,
           yuklenen_rota >= 0 ? yuklenen_rota : 0,
           yuklenen_kargo >= 0 ? yuklenen_kargo : 0);
    return sys;
}

void sistem_calistir(KargoSistemi *sys) {
    int secim;

    if (sys == NULL) {
        return;
    }

    for (;;) {
        printf("\n============================================================\n");
        printf("   KARGO DAGITIM VE ROTA OPTIMIZASYON SISTEMI (ARA SURUM)\n");
        printf("============================================================\n");
        printf("  1. Yeni Kargo Ekle (Standart / Ekspres)\n");
        printf("  2. Kargo Ara (Takip No - Hash Tablosu O(1))\n");
        printf("  3. Kargo Sil\n");
        printf("  4. Kargolari Listele\n");
        printf("  5. Oncelikli Kargo Kuyrugu (Min-Heap)\n");
        printf("  6. Sehir ve Rota Ag Yonetimi (Graf)\n");
        printf("  7. En Kisa Rota Hesapla (Dijkstra)       [Final Asamasi]\n");
        printf("  8. Siralama & Performans Testi (1k-100k)  [Final Asamasi]\n");
        printf("  9. Veri Yapisi Istatistikleri ve Rapor (IRaporlanabilir)\n");
        printf("  0. Cikis (Tum Bellegi Temizle)\n");
        printf("------------------------------------------------------------\n");

        secim = guvenli_tam_sayi_oku("Seciminiz: ", 0, 9);
        switch (secim) {
            case 1: menu_kargo_ekle(sys); break;
            case 2: menu_kargo_ara(sys); break;
            case 3: menu_kargo_sil(sys); break;
            case 4: menu_kargolari_listele(sys); break;
            case 5: menu_oncelikli_dagitim(sys); break;
            case 6: menu_graf_yonetimi(sys); break;
            case 7:
                printf("\n[BILGI] Dijkstra en kisa yol ve MST algoritmalari Final surumunde eklenecektir.\n");
                break;
            case 8:
                printf("\n[BILGI] Siralama karsilastirmalari ve 1.000-100.000 kayit performans olcumleri\n"
                       "        Final surumunde eklenecektir.\n");
                break;
            case 9: menu_istatistik_ve_rapor(sys); break;
            case 0:
                printf("Program sonlandiriliyor. Tum dinamik bellek temizleniyor...\n");
                return;
            default:
                break;
        }
    }
}

void sistem_yok_et(KargoSistemi *sys) {
    if (sys == NULL) {
        return;
    }
    hash_yok_et(sys->hash_tablosu);
    heap_yok_et(sys->oncelik_kuyrugu);
    bagli_liste_yok_et(sys->kargo_listesi, 1);
    graf_yok_et(sys->graf);
    free(sys);
}
