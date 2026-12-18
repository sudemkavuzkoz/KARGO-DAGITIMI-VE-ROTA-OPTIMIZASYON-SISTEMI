#include "sistem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void sistem_otomatik_takip_no_uret(const KargoSistemi *sys, char *tampon, size_t boyut) {
    unsigned long bas_boyut;
    unsigned long bas_sira;
    unsigned long no;

    if (sys == NULL || tampon == NULL || boyut == 0) {
        return;
    }

    bas_boyut = (unsigned long)sys->kargo_listesi->boyut + 10001UL;
    bas_sira = sys->sonraki_kayit_sirasi + 10000UL;
    no = bas_sira > bas_boyut ? bas_sira : bas_boyut;

    do {
        snprintf(tampon, boyut, "TRK%05lu", no);
        no++;
    } while (hash_ara(sys->hash_tablosu, tampon) != NULL ||
             yigit_takip_var_mi(sys->islem_yigiti, tampon));
}

/* =========================================================================
 * Ortak Is Mantigi (Konsol ve GUI): tum veri yapilari her zaman senkron kalir
 * ========================================================================= */

int sistem_kargo_yapilara_kaydet(KargoSistemi *sys, Kargo *kargo, EklemeKonumu konum, size_t indeks) {
    int ok;

    if (sys == NULL || kargo == NULL) {
        return 0;
    }
    if (hash_ara(sys->hash_tablosu, kargo->takip_no) != NULL) {
        return 0; /* ayni takip numarali kargo zaten kayitli */
    }
    if (konum == EKLE_BASA) {
        ok = bagli_liste_ekle_basa(sys->kargo_listesi, kargo);
    } else if (konum == EKLE_ARAYA) {
        ok = bagli_liste_ekle_araya(sys->kargo_listesi, indeks, kargo);
    } else {
        ok = bagli_liste_ekle_sona(sys->kargo_listesi, kargo);
    }
    if (!ok) {
        return 0;
    }

    hash_ekle(sys->hash_tablosu, kargo);
    trie_ekle(sys->alici_trie, kargo->alici, kargo);
    trie_ekle(sys->sehir_trie, kargo->hedef_sehir, kargo);
    bst_ekle(sys->agirlik_bst, kargo);

    if (kargo->durum == DURUM_BEKLEMEDE) {
        heap_ekle(sys->oncelik_kuyrugu, kargo);
    } else if (kargo->durum == DURUM_DAGITIMDA) {
        kuyruk_enqueue(sys->teslimat_kuyrugu, kargo);
    }
    return 1;
}

void sistem_kargo_yapilardan_cikar(KargoSistemi *sys, Kargo *kargo) {
    if (sys == NULL || kargo == NULL) {
        return;
    }
    trie_sil(sys->alici_trie, kargo->alici, kargo);
    trie_sil(sys->sehir_trie, kargo->hedef_sehir, kargo);
    bst_sil(sys->agirlik_bst, kargo);
    hash_sil(sys->hash_tablosu, kargo->takip_no);
    heap_sil(sys->oncelik_kuyrugu, kargo->takip_no);
    kuyruk_sil(sys->teslimat_kuyrugu, kargo->takip_no);
    bagli_liste_sil(sys->kargo_listesi, kargo->takip_no, 0);
}

int sistem_kargo_ekle(KargoSistemi *sys, Kargo *kargo, EklemeKonumu konum, size_t indeks) {
    if (!sistem_kargo_yapilara_kaydet(sys, kargo, konum, indeks)) {
        return 0;
    }
    yigit_push(sys->islem_yigiti, ISLEM_EKLE, kargo, 0);
    return 1;
}

int sistem_kargo_sil(KargoSistemi *sys, const char *takip_no) {
    Kargo *kargo;

    if (sys == NULL || takip_no == NULL) {
        return 0;
    }
    kargo = hash_ara(sys->hash_tablosu, takip_no);
    if (kargo == NULL) {
        return 0;
    }
    sistem_kargo_yapilardan_cikar(sys, kargo);
    /* Nesne bellekte tutulur: geri al yigiti sahibi olur (yigit yok edilirken serbest birakilir) */
    if (!yigit_push(sys->islem_yigiti, ISLEM_SIL, kargo, 1)) {
        kargo_yok_et(kargo);
    }
    return 1;
}

Kargo *sistem_dagitima_cikar(KargoSistemi *sys) {
    Kargo *kargo;

    if (sys == NULL) {
        return NULL;
    }
    kargo = heap_en_oncelikli_cikar(sys->oncelik_kuyrugu);
    if (kargo == NULL) {
        return NULL;
    }
    kargo->durum = DURUM_DAGITIMDA;
    if (!kuyruk_enqueue(sys->teslimat_kuyrugu, kargo)) {
        kargo->durum = DURUM_BEKLEMEDE;
        heap_ekle(sys->oncelik_kuyrugu, kargo);
        return NULL;
    }
    yigit_push(sys->islem_yigiti, ISLEM_DAGITIMA_CIKAR, kargo, 0);
    return kargo;
}

Kargo *sistem_teslim_et(KargoSistemi *sys) {
    Kargo *kargo;

    if (sys == NULL) {
        return NULL;
    }
    kargo = kuyruk_dequeue(sys->teslimat_kuyrugu);
    if (kargo != NULL) {
        kargo->durum = DURUM_TESLIM_EDILDI;
        yigit_push(sys->islem_yigiti, ISLEM_TESLIM_ET, kargo, 0);
    }
    return kargo;
}

int sistem_geri_al(KargoSistemi *sys, char *mesaj, size_t mesaj_boyutu) {
    IslemKaydi kayit;
    char takip_no[24];

    if (mesaj != NULL && mesaj_boyutu > 0) {
        mesaj[0] = '\0';
    }
    if (sys == NULL || !yigit_pop(sys->islem_yigiti, &kayit)) {
        if (mesaj != NULL && mesaj_boyutu > 0) {
            snprintf(mesaj, mesaj_boyutu, "[BİLGİ] Geri alınacak işlem yok (işlem geçmişi yığıtı boş).");
        }
        return 0;
    }

    guvenli_strncpy(takip_no, kayit.kargo->takip_no, sizeof(takip_no));

    if (kayit.tip == ISLEM_EKLE) {
        if (hash_ara(sys->hash_tablosu, takip_no) == kayit.kargo) {
            sistem_kargo_yapilardan_cikar(sys, kayit.kargo);
            kargo_yok_et(kayit.kargo);
            if (mesaj != NULL) {
                snprintf(mesaj, mesaj_boyutu, "[GERİ ALINDI] '%s' kargosunun EKLENMESİ geri alındı (kargo sistemden kaldırıldı).", takip_no);
            }
        } else {
            if (mesaj != NULL) {
                snprintf(mesaj, mesaj_boyutu, "[BİLGİ] '%s' kargosu zaten sistemde değil.", takip_no);
            }
            return 0;
        }
    } else if (kayit.tip == ISLEM_SIL) {
        if (sistem_kargo_yapilara_kaydet(sys, kayit.kargo, EKLE_SONA, 0)) {
            if (mesaj != NULL) {
                snprintf(mesaj, mesaj_boyutu, "[GERİ ALINDI] '%s' kargosunun SİLİNMESİ geri alındı (kargo tüm yapılara geri yüklendi).", takip_no);
            }
        } else {
            kargo_yok_et(kayit.kargo);
            if (mesaj != NULL) {
                snprintf(mesaj, mesaj_boyutu, "[HATA] '%s' kargosu geri yüklenemedi (aynı takip no yeniden kullanılmış).", takip_no);
            }
            return 0;
        }
    } else if (kayit.tip == ISLEM_TESLIM_ET) {
        if (hash_ara(sys->hash_tablosu, takip_no) == kayit.kargo &&
            kayit.kargo->durum == DURUM_TESLIM_EDILDI) {
            kayit.kargo->durum = DURUM_DAGITIMDA;
            kuyruk_enqueue_on(sys->teslimat_kuyrugu, kayit.kargo);
            if (mesaj != NULL) {
                snprintf(mesaj, mesaj_boyutu, "[GERİ ALINDI] '%s' kargosunun TESLİMATI geri alındı (FIFO kuyruk başına döndürüldü).", takip_no);
            }
        } else {
            if (mesaj != NULL) {
                snprintf(mesaj, mesaj_boyutu, "[BİLGİ] '%s' kargosunun teslimat durumu değiştiği için geri alınamadı.", takip_no);
            }
            return 0;
        }
    } else {
        if (hash_ara(sys->hash_tablosu, takip_no) == kayit.kargo &&
            kayit.kargo->durum == DURUM_DAGITIMDA) {
            kuyruk_sil(sys->teslimat_kuyrugu, takip_no);
            kayit.kargo->durum = DURUM_BEKLEMEDE;
            heap_ekle(sys->oncelik_kuyrugu, kayit.kargo);
            if (mesaj != NULL) {
                snprintf(mesaj, mesaj_boyutu, "[GERİ ALINDI] '%s' kargosunun DAĞITIMA ÇIKARILMASI geri alındı (Min-Heap kuyruğuna döndürüldü).", takip_no);
            }
        } else {
            if (mesaj != NULL) {
                snprintf(mesaj, mesaj_boyutu, "[BİLGİ] '%s' kargosu artık dağıtımda olmadığı için geri alınamadı.", takip_no);
            }
            return 0;
        }
    }
    return 1;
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
    int konum_secim;
    int konum_indeks = 0;
    OncelikSeviyesi oncelik;
    Kargo *yeni = NULL;

    printf("\n--- YENI KARGO EKLE ---\n");
    guvenli_metin_oku("Takip No (Otomatik icin 'OTO' yazin): ", takip_no, sizeof(takip_no));
    if (metin_esit_duyarsiz(takip_no, "OTO")) {
        sistem_otomatik_takip_no_uret(sys, takip_no, sizeof(takip_no));
        printf("[BILGI] Olusturulan Takip No: %s\n", takip_no);
    } else if (hash_ara(sys->hash_tablosu, takip_no) != NULL) {
        printf("[HATA] '%s' takip numarali bir kargo zaten kayitli.\n", takip_no);
        return;
    }

    tip_secim = guvenli_tam_sayi_oku(
        "Kargo Tipi (1: Standart, 2: Ekspres, 3: Kirilabilir): ", 1, 3);
    guvenli_metin_oku("Gonderici Adi Soyadi: ", gonderici, sizeof(gonderici));
    guvenli_metin_oku("Alici Adi Soyadi    : ", alici, sizeof(alici));
    guvenli_metin_oku("Kaynak Sehir        : ", kaynak, sizeof(kaynak));
    guvenli_metin_oku("Hedef Sehir         : ", hedef, sizeof(hedef));
    if (metin_esit_turkce_duyarsiz(kaynak, hedef)) {
        printf("[HATA] Kaynak ve hedef sehir ayni olamaz.\n");
        return;
    }
    agirlik = guvenli_ondalik_oku("Agirlik (kg)        : ", 0.1, 10000.0);
    oncelik_secim = guvenli_tam_sayi_oku(
        "Oncelik (1: Acil, 2: Yuksek, 3: Normal): ", 1, 3);
    oncelik = (OncelikSeviyesi)oncelik_secim;
    konum_secim = guvenli_tam_sayi_oku(
        "Listeye Ekleme Konumu (1: Sona, 2: Basa, 3: Araya): ", 1, 3);
    if (konum_secim == 3) {
        konum_indeks = guvenli_tam_sayi_oku(
            "Kacinci siraya eklensin? (0 = basa, 1 = 2. sira ...): ", 0, 1000000);
    }

    {
        RotaSonucu rs;
        if (graf_dijkstra_en_kisa_yol(sys->graf, kaynak, hedef, &rs)) {
            size_t i;
            mesafe = rs.toplam_mesafe_km;
            printf("[DIJKSTRA] Optimum rota bulundu (%.1f km): ", mesafe);
            for (i = 0; i < rs.adim_sayisi; i++) {
                printf("%s%s", rs.yol_sehirleri[i]->ad,
                       (i + 1 < rs.adim_sayisi) ? " -> " : "\n");
            }
            graf_rota_sonucu_temizle(&rs);
        } else {
            printf("[BILGI] Graf aginda baglanti bulunamadi.\n");
            mesafe = guvenli_ondalik_oku("Tahmini mesafeyi (km) girin: ", 1.0, 20000.0);
        }
    }

    if (tip_secim == 1) {
        int sigorta = guvenli_tam_sayi_oku("Sigortali mi? (1: Evet, 0: Hayir): ", 0, 1);
        yeni = standart_kargo_olustur(takip_no, gonderici, alici, kaynak, hedef,
                                      agirlik, mesafe, oncelik, DURUM_BEKLEMEDE,
                                      sys->sonraki_kayit_sirasi++, sigorta);
    } else if (tip_secim == 2) {
        double hiz = guvenli_ondalik_oku("Hiz Katsayisi (1.2 - 3.0): ", 1.2, 3.0);
        int garanti = guvenli_tam_sayi_oku("Maksimum Teslimat Garantisi (saat): ", 4, 72);
        yeni = ekspres_kargo_olustur(takip_no, gonderici, alici, kaynak, hedef,
                                     agirlik, mesafe, oncelik, DURUM_BEKLEMEDE,
                                     sys->sonraki_kayit_sirasi++, hiz, garanti);
    } else {
        double hassasiyet = guvenli_ondalik_oku("Kirilganlik Derecesi (1.0 - 5.0): ", 1.0, 5.0);
        int ozel_kasa = guvenli_tam_sayi_oku("Darbe Emici Ozel Kasa? (1: Evet, 0: Hayir): ", 0, 1);
        yeni = kirilabilir_kargo_olustur(takip_no, gonderici, alici, kaynak, hedef,
                                         agirlik, mesafe, oncelik, DURUM_BEKLEMEDE,
                                         sys->sonraki_kayit_sirasi++, hassasiyet, ozel_kasa);
    }

    if (yeni == NULL) {
        printf("[HATA] Bellek yetersiz, kargo olusturulamadi.\n");
        return;
    }

    if (!sistem_kargo_ekle(sys, yeni, (EklemeKonumu)(konum_secim - 1), (size_t)konum_indeks)) {
        kargo_yok_et(yeni);
        printf("[HATA] Kargo listeye eklenemedi.\n");
        return;
    }

    printf("[BASARILI] Kargo tum veri yapilarina (Liste, Hash, Min-Heap, 2x Trie, BST) eklendi ve islem 'Geri Al' yigitina itildi.\n");
    arayuz_detayli_yazdir(kargo_rapor_arayuzu(yeni));
}

static void trie_onek_ara_ve_yazdir(const Trie *agac, const char *soru, const char *alan_etiketi) {
    char onek[64];
    Kargo *sonuclar[25];
    size_t toplam;
    size_t gosterilen;
    size_t i;

    guvenli_metin_oku(soru, onek, sizeof(onek));
    toplam = trie_on_ek_ara(agac, onek, sonuclar, 25);
    if (toplam == 0) {
        printf("[BILGI] '%s' oneki ile eslesen %s kaydi bulunamadi.\n", onek, alan_etiketi);
        return;
    }
    gosterilen = toplam < 25 ? toplam : 25;
    printf("\n[TRIE] '%s' %s oneki icin %zu eslesme bulundu (ilk %zu gosteriliyor):\n",
           onek, alan_etiketi, toplam, gosterilen);
    for (i = 0; i < gosterilen; i++) {
        printf("  %2zu. Alici: %-18s | ", i + 1, sonuclar[i]->alici);
        arayuz_ozet_yazdir(kargo_rapor_arayuzu(sonuclar[i]));
    }
}

static void bst_ziyaret_yazdir(Kargo *k, void *baglam) {
    size_t *sayac = (size_t *)baglam;
    if (k == NULL || sayac == NULL) {
        return;
    }
    if (*sayac >= 20) {
        (*sayac)++;
        return;
    }
    printf("  %2zu. %6.1f kg | ", *sayac + 1, k->agirlik_kg);
    arayuz_ozet_yazdir(kargo_rapor_arayuzu(k));
    (*sayac)++;
}

static void menu_kargo_ara(const KargoSistemi *sys) {
    int alt_secim;

    printf("\n--- KARGO ARAMA (HASH, TRIE, BST VE IKILI ARAMA) ---\n");
    printf("1. Takip Numarasi ile Ara (Hash Tablosu - O(1))\n");
    printf("2. Alici Adi Oneki ile Ara (Trie Agaci - O(L))\n");
    printf("3. Hedef Sehir Oneki ile Ara (Trie Agaci - O(L))\n");
    printf("4. Agirlik Araligi ile Ara (BST - O(h + k))\n");
    printf("5. Sirali Dizide Ikili Arama (MergeSort + Binary Search - O(log n))\n");
    alt_secim = guvenli_tam_sayi_oku("Seciminiz: ", 1, 5);

    if (alt_secim == 1) {
        char takip_no[24];
        Kargo *bulunan;
        guvenli_metin_oku("Aranacak Takip No: ", takip_no, sizeof(takip_no));

        bulunan = hash_ara(sys->hash_tablosu, takip_no);
        if (bulunan == NULL) {
            printf("[BILGI] '%s' takip numarali kargo bulunamadi.\n", takip_no);
            return;
        }
        arayuz_detayli_yazdir(kargo_rapor_arayuzu(bulunan));
    } else if (alt_secim == 2) {
        trie_onek_ara_ve_yazdir(sys->alici_trie,
                                "Alici adi oneki (orn. 'Ayse' veya 'Ah'): ",
                                "alici");
    } else if (alt_secim == 3) {
        trie_onek_ara_ve_yazdir(sys->sehir_trie,
                                "Hedef sehir oneki (orn. 'Ist' veya 'Ank'): ",
                                "hedef sehir");
    } else if (alt_secim == 4) {
        double min_kg = guvenli_ondalik_oku("Minimum agirlik (kg): ", 0.0, 10000.0);
        double max_kg = guvenli_ondalik_oku("Maksimum agirlik (kg): ", min_kg, 10000.0);
        Kargo *sonuclar[25];
        size_t toplam = bst_aralik_sorgu(sys->agirlik_bst, min_kg, max_kg, sonuclar, 25);
        size_t gosterilen = toplam < 25 ? toplam : 25;
        size_t i;
        if (toplam == 0) {
            printf("[BILGI] [%.1f - %.1f] kg araliginda kargo bulunamadi.\n", min_kg, max_kg);
        } else {
            printf("\n[BST] [%.1f - %.1f] kg araliginda %zu kayit bulundu (ilk %zu gosteriliyor):\n",
                   min_kg, max_kg, toplam, gosterilen);
            for (i = 0; i < gosterilen; i++) {
                printf("  %2zu. %6.1f kg | ", i + 1, sonuclar[i]->agirlik_kg);
                arayuz_ozet_yazdir(kargo_rapor_arayuzu(sonuclar[i]));
            }
        }
    } else {
        char takip_no[24];
        size_t n = 0;
        Kargo **dizi = bagli_liste_diziye_kopyala(sys->kargo_listesi, &n);
        SiralaMetrik m_sirala, m_ikili;
        long indeks;
        if (dizi == NULL || n == 0) {
            free(dizi);
            printf("[BILGI] Aranacak kargo kaydi yok.\n");
            return;
        }
        guvenli_metin_oku("Ikili Arama ile Aranacak Takip No: ", takip_no, sizeof(takip_no));
        siralama_mergesort(dizi, n, SIRALA_TAKIP_NO_ARTAN, &m_sirala);
        indeks = siralama_ikili_arama_takip_no(dizi, n, takip_no, &m_ikili);
        if (indeks >= 0) {
            printf("[IKILI ARAMA O(log n)] %zu kayit icinde %llu karsilastirmada (%.4f ms) bulundu (indis=%ld):\n",
                   n, m_ikili.karsilastirma_sayisi, m_ikili.sure_ms, indeks);
            arayuz_detayli_yazdir(kargo_rapor_arayuzu(dizi[indeks]));
        } else {
            printf("[BILGI] '%s' bulunamadi (%llu karsilastirma).\n",
                   takip_no, m_ikili.karsilastirma_sayisi);
        }
        free(dizi);
    }
}

static void menu_kargo_sil(KargoSistemi *sys) {
    char takip_no[24];
    Kargo *hedef;

    printf("\n--- KARGO SILME ---\n");
    guvenli_metin_oku("Silinecek Takip No: ", takip_no, sizeof(takip_no));

    hedef = hash_ara(sys->hash_tablosu, takip_no);
    if (hedef == NULL) {
        printf("[BILGI] '%s' takip numarali kargo sistemde bulunamadi.\n", takip_no);
        return;
    }

    sistem_kargo_sil(sys, takip_no);

    printf("[BASARILI] '%s' takip numarali kargo tum veri yapilarindan (Liste, Hash, Heap, Kuyruk, Trie, BST) silindi.\n",
           takip_no);
    printf("           (Islem 'Geri Al' yigitina itildi; Menu 10 -> Geri Al ile kargo geri getirilebilir.)\n");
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
        printf("2. En Oncelikli Kargoyu Dagitima Cikar & En Kisa Rota Ata (Extract-Min + Dijkstra)\n");
        printf("3. Kuyruktaki Kargolari Goruntule\n");
        printf("4. Takip No ile Kuyrukta Ara\n");
        printf("5. Min-Heap Agacini Ekrana Ciz (Gorsellestirme)\n");
        printf("6. Teslimat Kuyrugunu Goruntule (Queue - FIFO)\n");
        printf("7. Siradaki Kargoyu Teslim Et (Queue Dequeue)\n");
        printf("0. Ana Menuye Don\n");

        secim = guvenli_tam_sayi_oku("Seciminiz: ", 0, 7);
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
            Kargo *cikarilan = sistem_dagitima_cikar(sys);
            if (cikarilan == NULL) {
                printf("[BILGI] Oncelik kuyrugu bos.\n");
            } else {
                printf("[DAGITIMA CIKARILDI] (Min-Heap -> Teslimat Kuyrugu'na eklendi)\n");
                arayuz_detayli_yazdir(kargo_rapor_arayuzu(cikarilan));
                graf_dijkstra_yazdir(sys->graf, cikarilan->kaynak_sehir, cikarilan->hedef_sehir);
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
        } else if (secim == 6) {
            kuyruk_yazdir(sys->teslimat_kuyrugu, 25);
        } else if (secim == 7) {
            Kargo *teslim = sistem_teslim_et(sys);
            if (teslim == NULL) {
                printf("[BILGI] Teslimat kuyrugunda (dagitimda) kargo yok.\n");
            } else {
                printf("[TESLIM EDILDI - FIFO QUEUE DEQUEUE]\n");
                arayuz_detayli_yazdir(kargo_rapor_arayuzu(teslim));
            }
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

static void menu_rota_optimizasyon(const KargoSistemi *sys) {
    int secim;

    for (;;) {
        printf("\n--- ROTA OPTIMIZASYONU (DIJKSTRA & MST) ---\n");
        printf("1. Iki Sehir Arasi En Kisa Rota Hesapla (Dijkstra)\n");
        printf("2. Minimum Maliyetli Dagitim Omurgasi Olustur (MST - Kruskal)\n");
        printf("3. Minimum Maliyetli Dagitim Omurgasi Olustur (MST - Prim)\n");
        printf("4. Takip Numarasina Gore Kargo Rotasi Ciz (Hash + Dijkstra)\n");
        printf("5. Sehir Agi Genislik Oncelikli Dolasma (BFS)\n");
        printf("6. Sehir Agi Derinlik Oncelikli Dolasma (DFS)\n");
        printf("0. Ana Menuye Don\n");

        secim = guvenli_tam_sayi_oku("Seciminiz: ", 0, 6);
        if (secim == 0) {
            return;
        } else if (secim == 1) {
            char bas[48];
            char var[48];
            guvenli_metin_oku("Baslangic Sehri: ", bas, sizeof(bas));
            guvenli_metin_oku("Varis Sehri    : ", var, sizeof(var));
            graf_dijkstra_yazdir(sys->graf, bas, var);
        } else if (secim == 2) {
            MstSonucu mst;
            if (graf_mst_kruskal(sys->graf, &mst)) {
                graf_mst_sonucu_yazdir(&mst, "Kruskal Union-Find");
            } else {
                printf("[BILGI] Graf bos, MST hesaplanamadi.\n");
            }
            graf_mst_sonucu_temizle(&mst);
        } else if (secim == 3) {
            char bas[48];
            MstSonucu mst;
            guvenli_metin_oku("Prim Baslangic Sehri (orn. 'Ankara'): ", bas, sizeof(bas));
            if (graf_mst_prim(sys->graf, bas, &mst)) {
                graf_mst_sonucu_yazdir(&mst, "Prim");
            } else {
                printf("[BILGI] Graf bos, MST hesaplanamadi.\n");
            }
            graf_mst_sonucu_temizle(&mst);
        } else if (secim == 4) {
            char takip[24];
            Kargo *k;
            guvenli_metin_oku("Takip No: ", takip, sizeof(takip));
            k = hash_ara(sys->hash_tablosu, takip);
            if (k == NULL) {
                printf("[BILGI] '%s' takip numarali kargo bulunamadi.\n", takip);
            } else {
                arayuz_detayli_yazdir(kargo_rapor_arayuzu(k));
                graf_dijkstra_yazdir(sys->graf, k->kaynak_sehir, k->hedef_sehir);
            }
        } else if (secim == 5) {
            char bas[48];
            DolasimSonucu ds;
            guvenli_metin_oku("BFS Baslangic Sehri (orn. 'Istanbul'): ", bas, sizeof(bas));
            if (graf_bfs(sys->graf, bas, &ds)) {
                graf_dolasim_yazdir(&ds, "BFS", bas);
            } else {
                printf("[BILGI] '%s' sehri agda bulunamadi.\n", bas);
            }
            graf_dolasim_temizle(&ds);
        } else if (secim == 6) {
            char bas[48];
            DolasimSonucu ds;
            guvenli_metin_oku("DFS Baslangic Sehri (orn. 'Istanbul'): ", bas, sizeof(bas));
            if (graf_dfs(sys->graf, bas, &ds)) {
                graf_dolasim_yazdir(&ds, "DFS", bas);
            } else {
                printf("[BILGI] '%s' sehri agda bulunamadi.\n", bas);
            }
            graf_dolasim_temizle(&ds);
        }
    }
}

static void mevcut_kargolari_sirala_goster(const KargoSistemi *sys) {
    size_t n = 0;
    Kargo **orijinal;
    Kargo **calisma;
    int kriter_secim;
    SiralaKriter kriter;
    SiralaMetrik m_ins, m_qck, m_mrg, m_hp;
    size_t gosterilecek;
    size_t i;

    if (sys->kargo_listesi->boyut == 0) {
        printf("[BILGI] Siralanacak kargo bulunamadi.\n");
        return;
    }

    printf("\nSiralama Kriteri:\n");
    printf("1. Ucret (Artan)\n");
    printf("2. Ucret (Azalan)\n");
    printf("3. Agirlik (Artan)\n");
    printf("4. Takip No (A-Z)\n");
    printf("5. Oncelik Seviyesi (Acil -> Normal)\n");
    kriter_secim = guvenli_tam_sayi_oku("Seciminiz: ", 1, 5);
    kriter = (SiralaKriter)kriter_secim;

    orijinal = bagli_liste_diziye_kopyala(sys->kargo_listesi, &n);
    calisma = (Kargo **)malloc(n * sizeof(Kargo *));
    if (orijinal == NULL || calisma == NULL) {
        free(orijinal);
        free(calisma);
        printf("[HATA] Bellek yetersiz.\n");
        return;
    }

    if (n <= 10000) {
        memcpy(calisma, orijinal, n * sizeof(Kargo *));
        siralama_insertion_sort(calisma, n, kriter, &m_ins);
    } else {
        m_ins.sure_ms = -1.0;
    }

    memcpy(calisma, orijinal, n * sizeof(Kargo *));
    siralama_quicksort(calisma, n, kriter, &m_qck);

    memcpy(calisma, orijinal, n * sizeof(Kargo *));
    siralama_mergesort(calisma, n, kriter, &m_mrg);

    memcpy(calisma, orijinal, n * sizeof(Kargo *));
    siralama_heapsort(calisma, n, kriter, &m_hp);

    printf("\n=== 4 SIRALAMA ALGORITMASI KARSILASTIRMASI (N = %zu) ===\n", n);
    if (m_ins.sure_ms >= 0.0) {
        printf("  InsertionSort : %8.3f ms | Karsilastirma: %8llu | Tasima: %llu\n",
               m_ins.sure_ms, m_ins.karsilastirma_sayisi, m_ins.tasima_sayisi);
    }
    printf("  QuickSort     : %8.3f ms | Karsilastirma: %8llu | Tasima: %llu\n",
           m_qck.sure_ms, m_qck.karsilastirma_sayisi, m_qck.tasima_sayisi);
    printf("  MergeSort     : %8.3f ms | Karsilastirma: %8llu | Tasima: %llu\n",
           m_mrg.sure_ms, m_mrg.karsilastirma_sayisi, m_mrg.tasima_sayisi);
    printf("  HeapSort      : %8.3f ms | Karsilastirma: %8llu | Tasima: %llu\n",
           m_hp.sure_ms, m_hp.karsilastirma_sayisi, m_hp.tasima_sayisi);

    gosterilecek = n < 15 ? n : 15;
    printf("\n--- Siralanmis Kayitlar (Ilk %zu) ---\n", gosterilecek);
    for (i = 0; i < gosterilecek; i++) {
        arayuz_ozet_yazdir(kargo_rapor_arayuzu(calisma[i]));
    }

    free(calisma);
    free(orijinal);
}

static void veri_dosya_yolu_coz(const char *varsayilan, char *hedef, size_t boyut) {
    FILE *fp;
    char ust_dizin_yolu[256];

    fp = fopen(varsayilan, "r");
    if (fp != NULL) {
        fclose(fp);
        guvenli_strncpy(hedef, varsayilan, boyut);
        return;
    }

    snprintf(ust_dizin_yolu, sizeof(ust_dizin_yolu), "../%s", varsayilan);
    fp = fopen(ust_dizin_yolu, "r");
    if (fp != NULL) {
        fclose(fp);
        guvenli_strncpy(hedef, ust_dizin_yolu, boyut);
        return;
    }

    guvenli_strncpy(hedef, varsayilan, boyut);
}

static void menu_siralama_ve_performans(const KargoSistemi *sys) {
    int secim;

    for (;;) {
        printf("\n--- SIRALAMA VE DENEYSEL PERFORMANS TESTLERI ---\n");
        printf("1. Mevcut Kargolari Sirala & 4 Algoritmayi Karsilastir\n");
        printf("2. 1.000 / 10.000 / 100.000 Kayit Olcek Deneyi Calistir (CSV Ciktili)\n");
        printf("3. Yeni Test CSV Veri Dosyasi Uret\n");
        printf("0. Ana Menuye Don\n");

        secim = guvenli_tam_sayi_oku("Seciminiz: ", 0, 3);
        if (secim == 0) {
            return;
        } else if (secim == 1) {
            mevcut_kargolari_sirala_goster(sys);
        } else if (secim == 2) {
            char perf_yolu[256];
            if (strncmp(sys->rota_dosyasi, "../", 3) == 0) {
                snprintf(perf_yolu, sizeof(perf_yolu), "../%s", VARSAYILAN_PERFORMANS_DOSYASI);
            } else {
                guvenli_strncpy(perf_yolu, VARSAYILAN_PERFORMANS_DOSYASI, sizeof(perf_yolu));
            }
            performans_deneyi_calistir(perf_yolu, 0);
        } else if (secim == 3) {
            char dosya_yolu[256];
            int adet = guvenli_tam_sayi_oku("Kac kayitlik CSV uretilsin? (100 - 100000): ",
                                            100, 100000);
            guvenli_metin_oku("Hedef CSV yolu (orn. 'veri/kargolar_test.csv'): ",
                              dosya_yolu, sizeof(dosya_yolu));
            if (dosya_sentetik_kargo_csv_uret(dosya_yolu, sys->graf, (size_t)adet) > 0) {
                printf("[BASARILI] %d kayit '%s' dosyasina yazildi.\n", adet, dosya_yolu);
            } else {
                printf("[HATA] '%s' dosyasi olusturulamadi.\n", dosya_yolu);
            }
        }
    }
}

static void menu_istatistik_ve_rapor(const KargoSistemi *sys) {
    ListeDugum *gecici;
    double toplam_ucret = 0.0;
    size_t standart_say = 0;
    size_t ekspres_say = 0;
    size_t kirilabilir_say = 0;

    printf("\n=== SISTEM ISTATISTIKLERI VE POLIMORFIK RAPOR ===\n");
    arayuz_ozet_yazdir(graf_rapor_arayuzu(sys->graf));
    hash_istatistik_yazdir(sys->hash_tablosu);
    printf("  [Min-Heap Kuyruk] Bekleyen Oncelikli Kargo: %zu (Kapasite: %zu)\n",
           sys->oncelik_kuyrugu->boyut, sys->oncelik_kuyrugu->kapasite);
    printf("  [Bagli Liste]     Toplam Kargo Kaydi     : %zu\n",
           sys->kargo_listesi->boyut);
    printf("  [Trie Agaci]      Alici Kaydi: %zu (Dugum: %zu) | Sehir Kaydi: %zu (Dugum: %zu)\n",
           sys->alici_trie->kayit_sayisi, sys->alici_trie->dugum_sayisi,
           sys->sehir_trie->kayit_sayisi, sys->sehir_trie->dugum_sayisi);
    printf("  [Agirlik BST]     Dugum: %zu | Yukseklik: %zu\n",
           sys->agirlik_bst->dugum_sayisi, bst_yukseklik(sys->agirlik_bst));
    printf("  [Teslimat Kuyruk] Dagitimdaki Kargo (FIFO): %zu | [Islem Yigiti (Undo)] Kayit: %zu\n",
           sys->teslimat_kuyrugu->boyut, sys->islem_yigiti->boyut);

    gecici = sys->kargo_listesi->bas;
    while (gecici != NULL) {
        const Kargo *k = gecici->veri;
        toplam_ucret += kargo_ucret_hesapla(k);
        if (k->tip == KARGO_TIP_STANDART) standart_say++;
        else if (k->tip == KARGO_TIP_EKSPRES) ekspres_say++;
        else if (k->tip == KARGO_TIP_KIRILABILIR) kirilabilir_say++;
        gecici = gecici->sonraki;
    }

    printf("  [Polimorfik Dagilim] Standart: %zu | Ekspres: %zu | Kirilabilir: %zu | Toplam Tutar: %.2f TL\n",
           standart_say, ekspres_say, kirilabilir_say, toplam_ucret);

    hash_kova_gorsellestir(sys->hash_tablosu, 5);
    heap_agac_gorsellestir(sys->oncelik_kuyrugu, 2);
    bst_gorsellestir(sys->agirlik_bst, 3, 15);
    trie_gorsellestir(sys->alici_trie, 4, 15);
}

static void menu_yigit_ve_bst(KargoSistemi *sys) {
    int secim;

    for (;;) {
        printf("\n--- ISLEM YIGITI (STACK/UNDO) & AGIRLIK BST ---\n");
        printf("1. Islem Gecmisini Goruntule (Stack - LIFO)\n");
        printf("2. Son Islemi Geri Al (Stack Pop / Undo)\n");
        printf("3. Agirlik BST Inorder Dolasma (Artan Agirlik Sirasi)\n");
        printf("4. Agirlik BST Preorder / Postorder Dolasma\n");
        printf("5. En Hafif / En Agir Kargo (BST Min / Max) & Agac Cizimi\n");
        printf("0. Ana Menuye Don\n");

        secim = guvenli_tam_sayi_oku("Seciminiz: ", 0, 5);
        if (secim == 0) {
            return;
        } else if (secim == 1) {
            yigit_yazdir(sys->islem_yigiti, 20);
        } else if (secim == 2) {
            char msg[256];
            sistem_geri_al(sys, msg, sizeof(msg));
            printf("%s\n", msg);
        } else if (secim == 3) {
            size_t sayac = 0;
            printf("\n=== AGIRLIK BST INORDER (ILK 20 KAYIT) ===\n");
            bst_inorder(sys->agirlik_bst, bst_ziyaret_yazdir, &sayac);
        } else if (secim == 4) {
            int tur = guvenli_tam_sayi_oku("1: Preorder, 2: Postorder: ", 1, 2);
            size_t sayac = 0;
            if (tur == 1) {
                printf("\n=== AGIRLIK BST PREORDER (ILK 20 KAYIT) ===\n");
                bst_preorder(sys->agirlik_bst, bst_ziyaret_yazdir, &sayac);
            } else {
                printf("\n=== AGIRLIK BST POSTORDER (ILK 20 KAYIT) ===\n");
                bst_postorder(sys->agirlik_bst, bst_ziyaret_yazdir, &sayac);
            }
        } else if (secim == 5) {
            Kargo *min_k = bst_min(sys->agirlik_bst);
            Kargo *max_k = bst_max(sys->agirlik_bst);
            if (min_k != NULL) {
                printf("[BST MIN] En hafif kargo: %.2f kg (%s)\n", min_k->agirlik_kg, min_k->takip_no);
            }
            if (max_k != NULL) {
                printf("[BST MAX] En agir kargo : %.2f kg (%s)\n", max_k->agirlik_kg, max_k->takip_no);
            }
            bst_gorsellestir(sys->agirlik_bst, 3, 15);
        }
    }
}

KargoSistemi *sistem_olustur(const char *rota_dosyasi, const char *kargo_dosyasi) {
    KargoSistemi *sys = (KargoSistemi *)malloc(sizeof(KargoSistemi));
    int yuklenen_rota;
    int yuklenen_kargo;
    ListeDugum *cur;

    if (sys == NULL) {
        return NULL;
    }

    sys->kargo_listesi = bagli_liste_olustur();
    sys->hash_tablosu = hash_olustur(101);
    sys->oncelik_kuyrugu = heap_olustur(32);
    sys->graf = graf_olustur();
    sys->alici_trie = trie_olustur();
    sys->sehir_trie = trie_olustur();
    sys->agirlik_bst = bst_olustur();
    sys->teslimat_kuyrugu = kuyruk_olustur();
    sys->islem_yigiti = yigit_olustur(AZAMI_GERI_AL_ISLEMI);
    sys->sonraki_kayit_sirasi = 1;

    if (sys->kargo_listesi == NULL || sys->hash_tablosu == NULL ||
        sys->oncelik_kuyrugu == NULL || sys->graf == NULL ||
        sys->alici_trie == NULL || sys->sehir_trie == NULL ||
        sys->agirlik_bst == NULL || sys->teslimat_kuyrugu == NULL ||
        sys->islem_yigiti == NULL) {
        sistem_yok_et(sys);
        return NULL;
    }

    if (rota_dosyasi != NULL && strcmp(rota_dosyasi, VARSAYILAN_ROTA_DOSYASI) != 0) {
        guvenli_strncpy(sys->rota_dosyasi, rota_dosyasi, sizeof(sys->rota_dosyasi));
    } else {
        veri_dosya_yolu_coz(VARSAYILAN_ROTA_DOSYASI, sys->rota_dosyasi, sizeof(sys->rota_dosyasi));
    }

    if (kargo_dosyasi != NULL && strcmp(kargo_dosyasi, VARSAYILAN_KARGO_DOSYASI) != 0) {
        guvenli_strncpy(sys->kargo_dosyasi, kargo_dosyasi, sizeof(sys->kargo_dosyasi));
    } else {
        veri_dosya_yolu_coz(VARSAYILAN_KARGO_DOSYASI, sys->kargo_dosyasi, sizeof(sys->kargo_dosyasi));
    }

    yuklenen_rota = dosya_rotalari_yukle(sys->rota_dosyasi, sys->graf);
    yuklenen_kargo = dosya_kargolari_yukle(sys->kargo_dosyasi,
                                           sys->kargo_listesi,
                                           sys->hash_tablosu,
                                           sys->oncelik_kuyrugu,
                                           sys->alici_trie,
                                           sys->sehir_trie,
                                           &sys->sonraki_kayit_sirasi);
    sys->rota_dosya_eksik = (yuklenen_rota < 0) ? 1 : 0;
    sys->kargo_dosya_eksik = (yuklenen_kargo < 0) ? 1 : 0;

    for (cur = sys->kargo_listesi->bas; cur != NULL; cur = cur->sonraki) {
        bst_ekle(sys->agirlik_bst, cur->veri);
        if (cur->veri->durum == DURUM_DAGITIMDA) {
            kuyruk_enqueue(sys->teslimat_kuyrugu, cur->veri);
        }
    }

    printf("[SISTEM BASLATILDI - FINAL v1.0] Sehirler: %zu | Rotalar: %d | Kargolar: %d\n",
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
        printf("   KARGO DAGITIM VE ROTA OPTIMIZASYON SISTEMI (FINAL v1.0)\n");
        printf("============================================================\n");
        printf("  1. Yeni Kargo Ekle (Standart / Ekspres / Kirilabilir)\n");
        printf("  2. Kargo Ara (Hash O(1), Trie O(L), BST & Ikili Arama O(log n))\n");
        printf("  3. Kargo Sil (Geri Al Destekli)\n");
        printf("  4. Kargolari Listele\n");
        printf("  5. Oncelikli Kuyruk & Teslimat Kuyrugu (Min-Heap & FIFO Queue)\n");
        printf("  6. Sehir ve Rota Ag Yonetimi (Graf)\n");
        printf("  7. En Kisa Rota, MST & Dolasma (Dijkstra, Kruskal/Prim, BFS/DFS)\n");
        printf("  8. Siralama & Performans Testi (1k - 10k - 100k)\n");
        printf("  9. Veri Yapisi Istatistikleri ve Gorsellestirme\n");
        printf(" 10. Islem Gecmisi (Stack Geri Al) & Agirlik BST Dolasma\n");
        printf("  0. Verileri Kaydet ve Cikis (Tum Bellegi Temizle)\n");
        printf("------------------------------------------------------------\n");

        secim = guvenli_tam_sayi_oku("Seciminiz: ", 0, 10);
        switch (secim) {
            case 1: menu_kargo_ekle(sys); break;
            case 2: menu_kargo_ara(sys); break;
            case 3: menu_kargo_sil(sys); break;
            case 4: menu_kargolari_listele(sys); break;
            case 5: menu_oncelikli_dagitim(sys); break;
            case 6: menu_graf_yonetimi(sys); break;
            case 7: menu_rota_optimizasyon(sys); break;
            case 8: menu_siralama_ve_performans(sys); break;
            case 9: menu_istatistik_ve_rapor(sys); break;
            case 10: menu_yigit_ve_bst(sys); break;
            case 0: {
                int r_kay = dosya_rotalari_kaydet(sys->rota_dosyasi, sys->graf);
                int k_kay = dosya_kargolari_kaydet(sys->kargo_dosyasi, sys->kargo_listesi);
                printf("[KAYIT] %d rota '%s', %d kargo '%s' dosyasina kaydedildi.\n",
                       r_kay >= 0 ? r_kay : 0, sys->rota_dosyasi,
                       k_kay >= 0 ? k_kay : 0, sys->kargo_dosyasi);
                printf("Program sonlandiriliyor. Tum dinamik bellek temizleniyor...\n");
                return;
            }
            default:
                break;
        }
    }
}

void sistem_yok_et(KargoSistemi *sys) {
    if (sys == NULL) {
        return;
    }
    yigit_yok_et(sys->islem_yigiti);
    kuyruk_yok_et(sys->teslimat_kuyrugu);
    bst_yok_et(sys->agirlik_bst);
    trie_yok_et(sys->sehir_trie);
    trie_yok_et(sys->alici_trie);
    hash_yok_et(sys->hash_tablosu);
    heap_yok_et(sys->oncelik_kuyrugu);
    bagli_liste_yok_et(sys->kargo_listesi, 1);
    graf_yok_et(sys->graf);
    free(sys);
}
