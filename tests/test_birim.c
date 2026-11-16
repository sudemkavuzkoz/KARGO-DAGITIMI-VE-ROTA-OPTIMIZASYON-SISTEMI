#include "arayuz.h"
#include "bagli_liste.h"
#include "dosya_islemleri.h"
#include "graf.h"
#include "hash_tablosu.h"
#include "kargo.h"
#include "oncelik_kuyrugu.h"
#include "ortak.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int gecen_test = 0;

#define TEST_BASLA(ad) printf("[TEST] %s ... ", (ad))
#define TEST_BITIR()   do { printf("BASARILI\n"); gecen_test++; } while (0)

static void test_oop_ve_arayuz(void) {
    Kargo *kargolar[2];
    const IRaporlanabilir *raporlar[3];
    SehirGrafi *g;
    char csv_satir[512];
    double u0, u1;
    int s0, s1;
    size_t i;

    TEST_BASLA("Soyut Sinif, Kalitim, Polimorfizm ve IRaporlanabilir Arayuzu");

    kargolar[0] = standart_kargo_olustur("TRK-S1", "Ali", "Veli", "Istanbul", "Ankara",
                                         5.0, 450.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 1, 1);
    kargolar[1] = ekspres_kargo_olustur("TRK-E1", "Ayse", "Fatma", "Istanbul", "Ankara",
                                        5.0, 450.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 2, 2.0, 12);

    assert(kargolar[0] != NULL && kargolar[1] != NULL);

    /* Polimorfik metot cagrilarinin farkli sonuclar urettigini dogrula */
    u0 = kargo_ucret_hesapla(kargolar[0]);
    u1 = kargo_ucret_hesapla(kargolar[1]);
    assert(u0 < u1);

    s0 = kargo_teslim_suresi_hesapla(kargolar[0]);
    s1 = kargo_teslim_suresi_hesapla(kargolar[1]);
    assert(s1 < s0);

    assert(strcmp(kargo_tip_adi(kargolar[0]), "Standart Kargo") == 0);
    assert(strcmp(kargo_tip_adi(kargolar[1]), "Ekspres Kargo") == 0);

    /* Arayuz: hem Kargo alt siniflari hem SehirGrafi tarafindan uygulanir */
    g = graf_olustur();
    graf_rota_ekle(g, "Istanbul", "Ankara", 450.0, 1);

    raporlar[0] = kargo_rapor_arayuzu(kargolar[0]);
    raporlar[1] = kargo_rapor_arayuzu(kargolar[1]);
    raporlar[2] = graf_rapor_arayuzu(g);

    for (i = 0; i < 3; i++) {
        assert(raporlar[i] != NULL);
        assert(arayuz_tur_adi(raporlar[i]) != NULL);
        assert(arayuz_csv_olustur(raporlar[i], csv_satir, sizeof(csv_satir)) == 1);
        assert(strlen(csv_satir) > 5);
    }

    kargo_yok_et(kargolar[0]);
    kargo_yok_et(kargolar[1]);
    graf_yok_et(g);
    TEST_BITIR();
}

static void test_bagli_liste(void) {
    BagliListe *liste;
    Kargo *k1;
    Kargo *k2;
    Kargo *k3;

    TEST_BASLA("Cift Yonlu Bagli Liste (Ekleme, Arama, Silme)");

    liste = bagli_liste_olustur();
    assert(liste != NULL && liste->boyut == 0);

    k1 = standart_kargo_olustur("L1", "A", "B", "Izmir", "Ankara", 2.0, 580.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 1, 0);
    k2 = ekspres_kargo_olustur("L2", "C", "D", "Bursa", "Ankara", 3.0, 380.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 2, 1.5, 16);
    k3 = standart_kargo_olustur("L3", "E", "F", "Adana", "Mersin", 1.5, 70.0, ONCELIK_YUKSEK, DURUM_BEKLEMEDE, 3, 1);

    assert(bagli_liste_ekle_sona(liste, k1) == 1);
    assert(bagli_liste_ekle_sona(liste, k2) == 1);
    assert(bagli_liste_ekle_sona(liste, k3) == 1);
    assert(liste->boyut == 3);

    assert(bagli_liste_ara(liste, "l2") == k2);
    assert(bagli_liste_ara(liste, "YOK") == NULL);

    assert(bagli_liste_sil(liste, "L2", 1) == 1);
    assert(liste->boyut == 2);
    assert(bagli_liste_ara(liste, "L2") == NULL);

    assert(bagli_liste_sil(liste, "L1", 1) == 1);
    assert(bagli_liste_sil(liste, "L3", 1) == 1);
    assert(liste->boyut == 0);
    assert(bagli_liste_sil(liste, "L3", 1) == 0);

    bagli_liste_yok_et(liste, 1);
    TEST_BITIR();
}

static void test_hash_tablosu(void) {
    BagliListe *depo;
    HashTablosu *ht;
    int i;
    char takip[24];

    TEST_BASLA("Hash Tablosu (Ekleme, Cakisma Zincirleme, Arama, Silme)");

    depo = bagli_liste_olustur();
    ht = hash_olustur(29); /* Zincirleme cakismalarini test etmek icin kucuk asal boyut */
    assert(depo != NULL && ht != NULL);

    for (i = 0; i < 60; i++) {
        Kargo *k;
        snprintf(takip, sizeof(takip), "HT%04d", i);
        k = standart_kargo_olustur(takip, "G", "A", "Istanbul", "Izmir",
                                   1.0 + i * 0.5, 480.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE,
                                   (unsigned long)(i + 1), i % 2);
        assert(bagli_liste_ekle_sona(depo, k) == 1);
        assert(hash_ekle(ht, k) == 1);
    }

    assert(ht->eleman_sayisi == 60);
    assert(ht->cakisma_sayisi > 0);
    assert(hash_ekle(ht, bagli_liste_ara(depo, "HT0010")) == 0);

    assert(hash_ara(ht, "ht0025") != NULL);
    assert(hash_sil(ht, "HT0025") == 1);
    assert(hash_ara(ht, "HT0025") == NULL);
    assert(ht->eleman_sayisi == 59);
    assert(hash_ara(ht, "HT0059") != NULL);

    hash_yok_et(ht);
    bagli_liste_yok_et(depo, 1);
    TEST_BITIR();
}

static void test_min_heap_oncelik_kuyrugu(void) {
    OncelikKuyrugu *pq;
    Kargo *k_normal;
    Kargo *k_yuksek;
    Kargo *k_acil_std;
    Kargo *k_acil_exp1;
    Kargo *k_acil_exp2;

    TEST_BASLA("Min-Heap Oncelikli Kuyruk (Ekleme, Peek, Cikarim, Arama, Silme)");

    pq = heap_olustur(4);
    assert(pq != NULL);

    k_normal    = standart_kargo_olustur("H1", "G", "A", "Ankara", "Konya", 2.0, 260.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 1, 0);
    k_yuksek    = standart_kargo_olustur("H2", "G", "A", "Ankara", "Konya", 2.0, 260.0, ONCELIK_YUKSEK, DURUM_BEKLEMEDE, 2, 1);
    k_acil_std  = standart_kargo_olustur("H3", "G", "A", "Ankara", "Konya", 2.0, 260.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 3, 1);
    k_acil_exp1 = ekspres_kargo_olustur("H4", "G", "A", "Ankara", "Konya", 2.0, 260.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 4, 1.5, 12);
    k_acil_exp2 = ekspres_kargo_olustur("H5", "G", "A", "Ankara", "Konya", 2.0, 260.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 5, 1.8, 10);

    assert(heap_ekle(pq, k_normal) == 1);
    assert(heap_ekle(pq, k_yuksek) == 1);
    assert(heap_ekle(pq, k_acil_std) == 1);
    assert(heap_ekle(pq, k_acil_exp2) == 1);
    assert(heap_ekle(pq, k_acil_exp1) == 1);
    assert(pq->boyut == 5);

    assert(heap_en_oncelikli_gor(pq) == k_acil_exp1);
    assert(heap_ara(pq, "H2") == k_yuksek);

    assert(heap_sil(pq, "H3") == 1);
    assert(heap_ara(pq, "H3") == NULL);
    assert(pq->boyut == 4);

    assert(heap_en_oncelikli_cikar(pq) == k_acil_exp1);
    assert(heap_en_oncelikli_cikar(pq) == k_acil_exp2);
    assert(heap_en_oncelikli_cikar(pq) == k_yuksek);
    assert(heap_en_oncelikli_cikar(pq) == k_normal);
    assert(heap_en_oncelikli_cikar(pq) == NULL);

    kargo_yok_et(k_normal);
    kargo_yok_et(k_yuksek);
    kargo_yok_et(k_acil_std);
    kargo_yok_et(k_acil_exp1);
    kargo_yok_et(k_acil_exp2);
    heap_yok_et(pq);
    TEST_BITIR();
}

static void test_graf_ve_baslangic_dosyalari(void) {
    SehirGrafi *g;
    BagliListe *liste;
    HashTablosu *ht;
    OncelikKuyrugu *pq;
    unsigned long sira = 1;
    int r_say;
    int k_say;

    TEST_BASLA("Graf Temel Islemleri (Ekleme/Arama/Silme) ve Baslangic CSV Okuma");

    g = graf_olustur();
    assert(g != NULL);

    assert(graf_rota_ekle(g, "Istanbul", "Bursa", 155.0, 1) == 1);
    assert(graf_rota_ekle(g, "Bursa", "Ankara", 385.0, 1) == 1);
    assert(graf_sehir_ara(g, "bursa") != NULL);
    assert(graf_rota_ara(g, "Istanbul", "Bursa") != NULL);
    assert(fabs(graf_rota_ara(g, "Istanbul", "Bursa")->mesafe_km - 155.0) < 0.01);

    assert(graf_sehir_sil(g, "Bursa") == 1);
    assert(graf_sehir_ara(g, "Bursa") == NULL);
    assert(graf_rota_ara(g, "Istanbul", "Bursa") == NULL);
    graf_yok_et(g);

    /* Dosya okuma ve olmayan dosya korumasi */
    g = graf_olustur();
    liste = bagli_liste_olustur();
    ht = hash_olustur(101);
    pq = heap_olustur(32);

    assert(dosya_rotalari_yukle("veri/olmayan_rota.csv", g) == -1);
    assert(dosya_kargolari_yukle("veri/olmayan_kargo.csv", liste, ht, pq, &sira) == -1);

    r_say = dosya_rotalari_yukle("veri/rotalar.csv", g);
    k_say = dosya_kargolari_yukle("veri/kargolar.csv", liste, ht, pq, &sira);

    assert(r_say >= 10);
    assert(k_say >= 20);
    assert(liste->boyut == (size_t)k_say);
    assert(ht->eleman_sayisi == (size_t)k_say);

    hash_yok_et(ht);
    heap_yok_et(pq);
    bagli_liste_yok_et(liste, 1);
    graf_yok_et(g);
    TEST_BITIR();
}

int main(void) {
    konsol_utf8_ayarla();
    printf("============================================================\n");
    printf("  BLG203 KARGO DAGITIM SISTEMI (ARA SURUM v0.5) TESTLERI\n");
    printf("============================================================\n");

    test_oop_ve_arayuz();
    test_bagli_liste();
    test_hash_tablosu();
    test_min_heap_oncelik_kuyrugu();
    test_graf_ve_baslangic_dosyalari();

    printf("------------------------------------------------------------\n");
    printf("TUM TESTLER BASARIYLA TAMAMLANDI (%d/5 test paketi gecti).\n", gecen_test);
    printf("============================================================\n");
    return 0;
}
