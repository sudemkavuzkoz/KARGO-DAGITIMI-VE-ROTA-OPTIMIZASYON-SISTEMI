#include "arayuz.h"
#include "bagli_liste.h"
#include "dosya_islemleri.h"
#include "graf.h"
#include "hash_tablosu.h"
#include "kargo.h"
#include "oncelik_kuyrugu.h"
#include "ortak.h"
#include "siralama.h"
#include "sistem.h"
#include "teslimat_kuyrugu.h"
#include "trie.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int gecen_test = 0;

#define TEST_BASLA(ad) printf("[TEST] %s ... ", (ad))
#define TEST_BITIR()   do { printf("BASARILI\n"); gecen_test++; } while (0)

static void test_oop_ve_arayuz(void) {
    Kargo *kargolar[3];
    const IRaporlanabilir *raporlar[4];
    SehirGrafi *g;
    char csv_satir[512];
    double u0, u1, u2;
    int s0, s1, s2;
    size_t i;

    TEST_BASLA("Soyut Sinif, Kalitim (3 Alt Sinif), Polimorfizm ve IRaporlanabilir");

    kargolar[0] = standart_kargo_olustur("TRK-S1", "Ali", "Veli", "Istanbul", "Ankara",
                                         5.0, 450.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 1, 1);
    kargolar[1] = ekspres_kargo_olustur("TRK-E1", "Ayse", "Fatma", "Istanbul", "Ankara",
                                        5.0, 450.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 2, 2.0, 12);
    kargolar[2] = kirilabilir_kargo_olustur("TRK-K1", "Can", "Ece", "Istanbul", "Ankara",
                                            5.0, 450.0, ONCELIK_YUKSEK, DURUM_BEKLEMEDE, 3, 4.0, 1);

    assert(kargolar[0] != NULL && kargolar[1] != NULL && kargolar[2] != NULL);

    u0 = kargo_ucret_hesapla(kargolar[0]);
    u1 = kargo_ucret_hesapla(kargolar[1]);
    u2 = kargo_ucret_hesapla(kargolar[2]);
    assert(u0 < u2 && u2 < u1);

    s0 = kargo_teslim_suresi_hesapla(kargolar[0]);
    s1 = kargo_teslim_suresi_hesapla(kargolar[1]);
    s2 = kargo_teslim_suresi_hesapla(kargolar[2]);
    assert(s1 < s0 && s0 < s2);

    assert(strcmp(kargo_tip_adi(kargolar[0]), "Standart Kargo") == 0);
    assert(strcmp(kargo_tip_adi(kargolar[1]), "Ekspres Kargo") == 0);
    assert(strcmp(kargo_tip_adi(kargolar[2]), "Kirilabilir Kargo") == 0);

    g = graf_olustur();
    graf_rota_ekle(g, "Istanbul", "Ankara", 450.0, 1);

    raporlar[0] = kargo_rapor_arayuzu(kargolar[0]);
    raporlar[1] = kargo_rapor_arayuzu(kargolar[1]);
    raporlar[2] = kargo_rapor_arayuzu(kargolar[2]);
    raporlar[3] = graf_rapor_arayuzu(g);

    for (i = 0; i < 4; i++) {
        assert(raporlar[i] != NULL);
        assert(arayuz_tur_adi(raporlar[i]) != NULL);
        assert(arayuz_csv_olustur(raporlar[i], csv_satir, sizeof(csv_satir)) == 1);
        assert(strlen(csv_satir) > 5);
    }

    assert(strstr(csv_satir, "GRAF,") != NULL);
    assert(arayuz_csv_olustur(raporlar[2], csv_satir, sizeof(csv_satir)) == 1);
    assert(strstr(csv_satir, "4.00,1") != NULL);

    kargo_yok_et(kargolar[0]);
    kargo_yok_et(kargolar[1]);
    kargo_yok_et(kargolar[2]);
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
    k3 = kirilabilir_kargo_olustur("L3", "E", "F", "Adana", "Mersin", 1.5, 70.0, ONCELIK_YUKSEK, DURUM_BEKLEMEDE, 3, 3.0, 1);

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

static void test_hash_tablosu_ve_rehashing(void) {
    BagliListe *depo;
    HashTablosu *ht;
    int i;
    char takip[24];

    TEST_BASLA("Hash Tablosu (Zincirleme + 0.75 Otomatik Rehashing, Arama, Silme)");

    depo = bagli_liste_olustur();
    ht = hash_olustur(29);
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
    assert(ht->rehash_sayisi >= 2);
    assert(ht->kapasite > 100);
    assert(hash_doluluk_orani(ht) <= 0.75);
    assert(hash_ekle(ht, bagli_liste_ara(depo, "HT0010")) == 0);

    assert(hash_ara(ht, "ht0025") != NULL);
    assert(hash_sil(ht, "HT0025") == 1);
    assert(hash_ara(ht, "HT0025") == NULL);
    assert(ht->eleman_sayisi == 59);
    for (i = 0; i < 60; i++) {
        if (i == 25) continue;
        snprintf(takip, sizeof(takip), "HT%04d", i);
        assert(hash_ara(ht, takip) != NULL);
    }

    hash_yok_et(ht);
    bagli_liste_yok_et(depo, 1);
    TEST_BITIR();
}

static void test_min_heap_oncelik_kuyrugu(void) {
    OncelikKuyrugu *pq;
    Kargo *k_normal;
    Kargo *k_yuksek;
    Kargo *k_acil_std;
    Kargo *k_acil_kir;
    Kargo *k_acil_exp;

    TEST_BASLA("Min-Heap Oncelikli Kuyruk (Ekleme, Peek, Cikarim, Arama, Silme)");

    pq = heap_olustur(4);
    assert(pq != NULL);

    k_normal   = standart_kargo_olustur("H1", "G", "A", "Ankara", "Konya", 2.0, 260.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 1, 0);
    k_yuksek   = standart_kargo_olustur("H2", "G", "A", "Ankara", "Konya", 2.0, 260.0, ONCELIK_YUKSEK, DURUM_BEKLEMEDE, 2, 1);
    k_acil_std = standart_kargo_olustur("H3", "G", "A", "Ankara", "Konya", 2.0, 260.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 3, 1);
    k_acil_kir = kirilabilir_kargo_olustur("H4", "G", "A", "Ankara", "Konya", 2.0, 260.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 4, 3.5, 1);
    k_acil_exp = ekspres_kargo_olustur("H5", "G", "A", "Ankara", "Konya", 2.0, 260.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 5, 1.8, 10);

    assert(heap_ekle(pq, k_normal) == 1);
    assert(heap_ekle(pq, k_yuksek) == 1);
    assert(heap_ekle(pq, k_acil_std) == 1);
    assert(heap_ekle(pq, k_acil_kir) == 1);
    assert(heap_ekle(pq, k_acil_exp) == 1);
    assert(pq->boyut == 5);

    assert(heap_en_oncelikli_gor(pq) == k_acil_exp);
    assert(heap_ara(pq, "H2") == k_yuksek);

    assert(heap_sil(pq, "H3") == 1);
    assert(heap_ara(pq, "H3") == NULL);
    assert(pq->boyut == 4);

    assert(heap_en_oncelikli_cikar(pq) == k_acil_exp);
    assert(heap_en_oncelikli_cikar(pq) == k_acil_kir);
    assert(heap_en_oncelikli_cikar(pq) == k_yuksek);
    assert(heap_en_oncelikli_cikar(pq) == k_normal);
    assert(heap_en_oncelikli_cikar(pq) == NULL);

    kargo_yok_et(k_normal);
    kargo_yok_et(k_yuksek);
    kargo_yok_et(k_acil_std);
    kargo_yok_et(k_acil_kir);
    kargo_yok_et(k_acil_exp);
    heap_yok_et(pq);
    TEST_BITIR();
}

static void test_graf_dijkstra_ve_mst(void) {
    SehirGrafi *g;
    RotaSonucu rs;
    MstSonucu mst_k;
    MstSonucu mst_p;

    TEST_BASLA("Graf Algoritmalari: Dijkstra En Kisa Yol ve MST (Kruskal / Prim)");

    g = graf_olustur();
    assert(g != NULL);

    /* Cok durakli kisa yol dogrudan pahali kenardan daha kisa olmali */
    assert(graf_rota_ekle(g, "Istanbul", "Bursa", 155.0, 1) == 1);
    assert(graf_rota_ekle(g, "Bursa", "Eskisehir", 150.0, 1) == 1);
    assert(graf_rota_ekle(g, "Eskisehir", "Ankara", 235.0, 1) == 1);
    assert(graf_rota_ekle(g, "Istanbul", "Ankara", 600.0, 1) == 1);

    assert(graf_dijkstra_en_kisa_yol(g, "Istanbul", "Ankara", &rs) == 1);
    assert(rs.bulundu == 1);
    assert(fabs(rs.toplam_mesafe_km - 540.0) < 0.01);
    assert(rs.adim_sayisi == 4);
    assert(strcmp(rs.yol_sehirleri[0]->ad, "Istanbul") == 0);
    assert(strcmp(rs.yol_sehirleri[1]->ad, "Bursa") == 0);
    assert(strcmp(rs.yol_sehirleri[2]->ad, "Eskisehir") == 0);
    assert(strcmp(rs.yol_sehirleri[3]->ad, "Ankara") == 0);
    graf_rota_sonucu_temizle(&rs);

    /* Kendine mesafe 0 km, ulasilamayan dugum bulunamadi donmeli */
    assert(graf_dijkstra_en_kisa_yol(g, "Ankara", "Ankara", &rs) == 1);
    assert(fabs(rs.toplam_mesafe_km) < 0.001 && rs.adim_sayisi == 1);
    graf_rota_sonucu_temizle(&rs);

    assert(graf_sehir_ekle(g, "Trabzon") != NULL);
    assert(graf_dijkstra_en_kisa_yol(g, "Istanbul", "Trabzon", &rs) == 0);
    assert(rs.bulundu == 0);
    graf_rota_sonucu_temizle(&rs);

    /* Bagli bilesen uzerinde Kruskal == Prim toplam MST uzunlugu (155+150+235=540) */
    assert(graf_sehir_sil(g, "Trabzon") == 1);
    assert(graf_mst_kruskal(g, &mst_k) == 1);
    assert(graf_mst_prim(g, "Istanbul", &mst_p) == 1);
    assert(mst_k.tum_ag_bagli_mi == 1 && mst_p.tum_ag_bagli_mi == 1);
    assert(mst_k.kenar_sayisi == 3 && mst_p.kenar_sayisi == 3);
    assert(fabs(mst_k.toplam_mesafe_km - 540.0) < 0.01);
    assert(fabs(mst_p.toplam_mesafe_km - mst_k.toplam_mesafe_km) < 0.01);
    graf_mst_sonucu_temizle(&mst_k);
    graf_mst_sonucu_temizle(&mst_p);

    graf_yok_et(g);
    TEST_BITIR();
}

static void test_trie_ve_4_siralama_algoritmasi(void) {
    Trie *t;
    Kargo *dizi_ana[6];
    Kargo *calisma[6];
    Kargo *bulunanlar[10];
    SiralaMetrik m;
    size_t eslesen;
    size_t i;

    TEST_BASLA("Ileri Yapi (Trie Onek Arama) ve 4 Siralama Algoritmasi");

    dizi_ana[0] = standart_kargo_olustur("S1", "G", "Ay\xc5\x9f" "e Kaya", "Istanbul", "Ankara", 12.0, 450.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 1, 1);
    dizi_ana[1] = ekspres_kargo_olustur("S2", "G", "Ayse Demir", "Istanbul", "Izmir", 3.0, 480.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 2, 2.2, 12);
    dizi_ana[2] = kirilabilir_kargo_olustur("S3", "G", "Ahmet Yilmaz", "Ankara", "Konya", 8.0, 260.0, ONCELIK_YUKSEK, DURUM_BEKLEMEDE, 3, 4.5, 1);
    dizi_ana[3] = standart_kargo_olustur("S4", "G", "Zeynep Can", "Bursa", "Izmir", 1.2, 330.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 4, 0);
    dizi_ana[4] = ekspres_kargo_olustur("S5", "G", "Ahmet Kaya", "Adana", "Kayseri", 5.5, 315.0, ONCELIK_ACIL, DURUM_BEKLEMEDE, 5, 1.6, 18);
    dizi_ana[5] = kirilabilir_kargo_olustur("S6", "G", "Burak Acar", "Konya", "Antalya", 4.0, 300.0, ONCELIK_YUKSEK, DURUM_BEKLEMEDE, 6, 2.0, 0);

    t = trie_olustur();
    assert(t != NULL);
    for (i = 0; i < 6; i++) {
        assert(trie_ekle(t, dizi_ana[i]->alici, dizi_ana[i]) == 1);
    }

    /* Turkce UTF-8 ("Ayşe") ve ASCII ("Ayse") ayni "ay" onekiyle eslesmeli */
    eslesen = trie_on_ek_ara(t, "Ay", bulunanlar, 10);
    assert(eslesen == 2);
    eslesen = trie_on_ek_ara(t, "ahm", bulunanlar, 10);
    assert(eslesen == 2);

    assert(trie_sil(t, dizi_ana[0]->alici, dizi_ana[0]) == 1);
    assert(trie_on_ek_ara(t, "ays", bulunanlar, 10) == 1);
    assert(bulunanlar[0] == dizi_ana[1]);
    assert(trie_on_ek_ara(t, "olmayan", bulunanlar, 10) == 0);
    trie_yok_et(t);

    /* 4 Siralama algoritmasinin her biri ucreti artan sirada dogru siralamali */
    memcpy(calisma, dizi_ana, sizeof(dizi_ana));
    siralama_insertion_sort(calisma, 6, SIRALA_UCRET_ARTAN, &m);
    for (i = 0; i < 5; i++) assert(kargo_ucret_hesapla(calisma[i]) <= kargo_ucret_hesapla(calisma[i + 1]));

    memcpy(calisma, dizi_ana, sizeof(dizi_ana));
    siralama_quicksort(calisma, 6, SIRALA_UCRET_ARTAN, &m);
    for (i = 0; i < 5; i++) assert(kargo_ucret_hesapla(calisma[i]) <= kargo_ucret_hesapla(calisma[i + 1]));
    siralama_quicksort(calisma, 6, SIRALA_UCRET_AZALAN, &m);
    for (i = 0; i < 5; i++) assert(kargo_ucret_hesapla(calisma[i]) >= kargo_ucret_hesapla(calisma[i + 1]));

    memcpy(calisma, dizi_ana, sizeof(dizi_ana));
    assert(siralama_mergesort(calisma, 6, SIRALA_UCRET_ARTAN, &m) == 1);
    for (i = 0; i < 5; i++) assert(kargo_ucret_hesapla(calisma[i]) <= kargo_ucret_hesapla(calisma[i + 1]));

    memcpy(calisma, dizi_ana, sizeof(dizi_ana));
    siralama_heapsort(calisma, 6, SIRALA_UCRET_ARTAN, &m);
    for (i = 0; i < 5; i++) assert(kargo_ucret_hesapla(calisma[i]) <= kargo_ucret_hesapla(calisma[i + 1]));

    for (i = 0; i < 6; i++) {
        kargo_yok_et(dizi_ana[i]);
    }
    TEST_BITIR();
}

static void test_dosya_okuma_yazma_ve_kaydetme(void) {
    SehirGrafi *g;
    BagliListe *liste;
    HashTablosu *ht;
    OncelikKuyrugu *pq;
    Trie *tr_alici;
    Trie *tr_sehir;
    unsigned long sira = 1;
    int r_say;
    int k_say;
    int r_kay;
    int k_kay;
    int ust_dizin = 0;
    const char *rota_yol = "veri/rotalar.csv";
    const char *kargo_yol = "veri/kargolar.csv";
    const char *tmp_rota = "veri/_tmp_test_rotalar.csv";
    const char *tmp_kargo = "veri/_tmp_test_kargolar.csv";
    FILE *probe;
    Kargo *kir_test;
    Kargo *sehir_sonuc[32];

    TEST_BASLA("CSV Dosya Okuma, Eksik Dosya Korumasi ve Kaydedip Tekrar Okuma");

    probe = fopen(rota_yol, "r");
    if (probe == NULL) {
        probe = fopen("../veri/rotalar.csv", "r");
        if (probe != NULL) {
            ust_dizin = 1;
            fclose(probe);
        }
    } else {
        fclose(probe);
    }
    if (ust_dizin) {
        rota_yol = "../veri/rotalar.csv";
        kargo_yol = "../veri/kargolar.csv";
        tmp_rota = "../veri/_tmp_test_rotalar.csv";
        tmp_kargo = "../veri/_tmp_test_kargolar.csv";
    }

    g = graf_olustur();
    liste = bagli_liste_olustur();
    ht = hash_olustur(101);
    pq = heap_olustur(32);
    tr_alici = trie_olustur();
    tr_sehir = trie_olustur();

    assert(dosya_rotalari_yukle("veri/olmayan_rota.csv", g) == -1);
    assert(dosya_kargolari_yukle("veri/olmayan_kargo.csv", liste, ht, pq, tr_alici, tr_sehir, &sira) == -1);

    r_say = dosya_rotalari_yukle(rota_yol, g);
    k_say = dosya_kargolari_yukle(kargo_yol, liste, ht, pq, tr_alici, tr_sehir, &sira);

    assert(r_say >= 16);
    assert(k_say >= 1000);
    assert(liste->boyut == (size_t)k_say);
    assert(ht->eleman_sayisi == (size_t)k_say);
    assert(tr_alici->kayit_sayisi == (size_t)k_say);
    assert(tr_sehir->kayit_sayisi == (size_t)k_say);
    assert(trie_on_ek_ara(tr_sehir, "Ank", sehir_sonuc, 32) > 0);

    /* KirilabilirKargo ekleyip CSV yaz + yeniden yukle (round-trip) test et */
    kir_test = kirilabilir_kargo_olustur("TRK-TMP9", "TestG", "TestA", "Istanbul", "Ankara",
                                         3.5, 450.0, ONCELIK_YUKSEK, DURUM_BEKLEMEDE, sira++, 4.5, 1);
    assert(bagli_liste_ekle_sona(liste, kir_test) == 1);
    assert(hash_ekle(ht, kir_test) == 1);

    r_kay = dosya_rotalari_kaydet(tmp_rota, g);
    k_kay = dosya_kargolari_kaydet(tmp_kargo, liste);
    assert(r_kay == r_say);
    assert(k_kay == k_say + 1);

    trie_yok_et(tr_sehir);
    trie_yok_et(tr_alici);
    hash_yok_et(ht);
    heap_yok_et(pq);
    bagli_liste_yok_et(liste, 1);
    graf_yok_et(g);

    /* Gecici CSV dosyalarindan yeni temiz yapilara geri yukle ve dogrula */
    g = graf_olustur();
    liste = bagli_liste_olustur();
    ht = hash_olustur(101);
    pq = heap_olustur(32);
    tr_alici = trie_olustur();
    tr_sehir = trie_olustur();
    sira = 1;

    assert(dosya_rotalari_yukle(tmp_rota, g) == r_say);
    assert(dosya_kargolari_yukle(tmp_kargo, liste, ht, pq, tr_alici, tr_sehir, &sira) == k_say + 1);
    kir_test = hash_ara(ht, "TRK-TMP9");
    assert(kir_test != NULL && kir_test->tip == KARGO_TIP_KIRILABILIR);
    assert(fabs(((KirilabilirKargo *)kir_test)->kirilganlik_derecesi - 4.5) < 0.01);
    assert(((KirilabilirKargo *)kir_test)->ozel_paketleme_mi == 1);

    trie_yok_et(tr_sehir);
    trie_yok_et(tr_alici);
    hash_yok_et(ht);
    heap_yok_et(pq);
    bagli_liste_yok_et(liste, 1);
    graf_yok_et(g);

    remove(tmp_rota);
    remove(tmp_kargo);
    TEST_BITIR();
}

typedef struct TestZiyaretSayac {
    size_t adet;
    double son_agirlik;
} TestZiyaretSayac;

static void test_bst_inorder_ziyaret(Kargo *k, void *baglam) {
    TestZiyaretSayac *zs = (TestZiyaretSayac *)baglam;
    assert(k->agirlik_kg >= zs->son_agirlik);
    zs->son_agirlik = k->agirlik_kg;
    zs->adet++;
}

static void test_bst_say_ziyaret(Kargo *k, void *baglam) {
    size_t *n = (size_t *)baglam;
    (void)k;
    (*n)++;
}

static void test_v9_liste_yigit_kuyruk_bst_bfs_dfs_ikili_arama(void) {
    BagliListe *bl;
    Kargo *k1, *k2, *k3, *k4, *k5;
    Bst *bst;
    TestZiyaretSayac in_say = {0, -1.0};
    size_t pre_say = 0, post_say = 0;
    Kargo *aralik_sonuc[8];
    SehirGrafi *g;
    DolasimSonucu ds;
    MstSonucu mst_k;
    MstSonucu mst_p;
    Kargo *sirali_dizi[5];
    SiralaMetrik m_ikili;
    KargoSistemi *sys;
    Kargo *ek_kargo;
    Kargo *cikarilan;
    char undo_msg[256];
    size_t onceki_boyut;

    TEST_BASLA("Basa/Araya Liste, Yigit(Undo), Kuyruk(FIFO), BST(3 Silme), BFS/DFS, Ikili Arama");

    /* 1. Bagli Liste: basa / araya / sona ekleme sirasi */
    bl = bagli_liste_olustur();
    k1 = standart_kargo_olustur("TRK-03", "G", "A", "Istanbul", "Ankara", 10.0, 450.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 1, 0);
    k2 = standart_kargo_olustur("TRK-01", "G", "A", "Istanbul", "Ankara", 5.0, 450.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 2, 0);
    k3 = standart_kargo_olustur("TRK-02", "G", "A", "Istanbul", "Ankara", 15.0, 450.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 3, 0);
    k4 = standart_kargo_olustur("TRK-04", "G", "A", "Istanbul", "Ankara", 3.0, 450.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 4, 0);
    k5 = standart_kargo_olustur("TRK-05", "G", "A", "Istanbul", "Ankara", 12.0, 450.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE, 5, 0);

    assert(bagli_liste_ekle_sona(bl, k1) == 1);      /* [k1] */
    assert(bagli_liste_ekle_basa(bl, k2) == 1);      /* [k2, k1] */
    assert(bagli_liste_ekle_araya(bl, 1, k3) == 1);  /* [k2, k3, k1] */
    assert(bl->bas->veri == k2 && bl->bas->sonraki->veri == k3 && bl->son->veri == k1);
    assert(bl->boyut == 3);
    bagli_liste_yok_et(bl, 0);

    /* 2. BST: ekle, ara, min/max, inorder/preorder/postorder, aralik sorgusu, 3 silme durumu */
    bst = bst_olustur();
    assert(bst_ekle(bst, k1) == 1);  /* kok 10 */
    assert(bst_ekle(bst, k2) == 1);  /* sol 5 */
    assert(bst_ekle(bst, k3) == 1);  /* sag 15 */
    assert(bst_ekle(bst, k4) == 1);  /* sol-sol 3 (yaprak) */
    assert(bst_ekle(bst, k5) == 1);  /* sag-sol 12 */
    assert(bst->dugum_sayisi == 5);
    assert(bst_min(bst) == k4);
    assert(bst_max(bst) == k3);
    assert(bst_ara(bst, 12.0, "TRK-05") == k5);
    assert(bst_aralik_sorgu(bst, 5.0, 13.0, aralik_sonuc, 8) == 3);

    bst_inorder(bst, test_bst_inorder_ziyaret, &in_say);
    assert(in_say.adet == 5);
    bst_preorder(bst, test_bst_say_ziyaret, &pre_say);
    bst_postorder(bst, test_bst_say_ziyaret, &post_say);
    assert(pre_say == 5 && post_say == 5);

    assert(bst_sil(bst, k4) == 1); /* Durum 1: yaprak (3) */
    assert(bst_sil(bst, k3) == 1); /* Durum 2: tek cocuklu (15 -> solunda 12) */
    assert(bst_sil(bst, k1) == 1); /* Durum 3: iki cocuklu (10 -> sol 5, sag 12) */
    assert(bst->dugum_sayisi == 2);
    assert(bst_ara(bst, 12.0, "TRK-05") == k5);
    assert(bst_ara(bst, 5.0, "TRK-01") == k2);
    bst_yok_et(bst);

    /* 3. Ikili Arama (Binary Search) */
    sirali_dizi[0] = k1; sirali_dizi[1] = k2; sirali_dizi[2] = k3; sirali_dizi[3] = k4; sirali_dizi[4] = k5;
    siralama_mergesort(sirali_dizi, 5, SIRALA_TAKIP_NO_ARTAN, &m_ikili);
    assert(siralama_ikili_arama_takip_no(sirali_dizi, 5, "TRK-04", &m_ikili) == 3);
    assert(m_ikili.sure_ms >= 0.0 && m_ikili.karsilastirma_sayisi > 0);
    assert(siralama_ikili_arama_takip_no(sirali_dizi, 5, "TRK-99", &m_ikili) == -1);
    siralama_mergesort(sirali_dizi, 5, SIRALA_UCRET_ARTAN, &m_ikili);
    assert(siralama_ikili_arama_ucret_alt_sinir(sirali_dizi, 5, 100.0, &m_ikili) <= 5);

    kargo_yok_et(k1); kargo_yok_et(k2); kargo_yok_et(k3); kargo_yok_et(k4); kargo_yok_et(k5);

    /* 4. Graf BFS, DFS ve Turkce sehir eslesmesi + tek yonlu MST + gecersiz Prim */
    g = graf_olustur();
    graf_rota_ekle(g, "Istanbul", "Ankara", 450.0, 1);
    graf_rota_ekle(g, "Ankara", "Konya", 260.0, 1);
    graf_rota_ekle(g, "Istanbul", "Bursa", 155.0, 1);
    assert(graf_sehir_ara(g, "\xc4\xb0stanbul") != NULL);
    assert(graf_bfs(g, "Istanbul", &ds) == 1 && ds.sayi == 4);
    graf_dolasim_temizle(&ds);
    assert(graf_dfs(g, "Istanbul", &ds) == 1 && ds.sayi == 4);
    graf_dolasim_temizle(&ds);
    assert(graf_mst_prim(g, "OlmayanSehir", &mst_p) == 0);
    graf_mst_sonucu_temizle(&mst_p);
    assert(graf_sehir_ekle(g, "Trabzon") != NULL);
    assert(graf_rota_ekle(g, "Trabzon", "Ankara", 720.0, 0) == 1);
    assert(graf_mst_kruskal(g, &mst_k) == 1 && mst_k.tum_ag_bagli_mi == 1 && mst_k.kenar_sayisi == 4);
    graf_mst_sonucu_temizle(&mst_k);
    graf_yok_et(g);

    /* 5. Entegre KargoSistemi: Ekle -> Dagitima Cikar (FIFO Kuyruk) -> Teslim Et -> Sil -> Geri Al (Stack) */
    sys = sistem_olustur(NULL, NULL);
    assert(sys != NULL);
    onceki_boyut = sys->kargo_listesi->boyut;

    ek_kargo = ekspres_kargo_olustur("TRK-UNDO1", "TestG", "TestA", "Istanbul", "Ankara",
                                     2.5, 450.0, ONCELIK_ACIL, DURUM_BEKLEMEDE,
                                     sys->sonraki_kayit_sirasi++, 2.0, 12);
    assert(sistem_kargo_ekle(sys, ek_kargo, EKLE_BASA, 0) == 1);
    assert(sys->kargo_listesi->boyut == onceki_boyut + 1);
    assert(sys->kargo_listesi->bas->veri == ek_kargo);

    cikarilan = sistem_dagitima_cikar(sys);
    assert(cikarilan != NULL && cikarilan->durum == DURUM_DAGITIMDA);
    assert(kuyruk_ara(sys->teslimat_kuyrugu, cikarilan->takip_no) == cikarilan);
    assert(sistem_geri_al(sys, undo_msg, sizeof(undo_msg)) == 1);
    assert(cikarilan->durum == DURUM_BEKLEMEDE);

    /* Teslim Et + Geri Al: teslim edilen kargo FIFO kuyrugun basina geri donmeli */
    if (kuyruk_peek(sys->teslimat_kuyrugu) != NULL) {
        Kargo *ilk_on = kuyruk_peek(sys->teslimat_kuyrugu);
        Kargo *teslim = sistem_teslim_et(sys);
        assert(teslim == ilk_on && teslim->durum == DURUM_TESLIM_EDILDI);
        assert(sistem_geri_al(sys, undo_msg, sizeof(undo_msg)) == 1);
        assert(teslim->durum == DURUM_DAGITIMDA);
        assert(kuyruk_peek(sys->teslimat_kuyrugu) == ilk_on);
    }

    assert(sistem_kargo_sil(sys, "TRK-UNDO1") == 1);
    assert(hash_ara(sys->hash_tablosu, "TRK-UNDO1") == NULL);
    assert(sistem_geri_al(sys, undo_msg, sizeof(undo_msg)) == 1);
    assert(hash_ara(sys->hash_tablosu, "TRK-UNDO1") == ek_kargo);

    /* Silinen otomatik takip no OTO uretiminde tekrar verilmemeli (Undo cakismasi onlenmeli) */
    {
        char oto1[24], oto2[24];
        Kargo *oto_k;
        sistem_otomatik_takip_no_uret(sys, oto1, sizeof(oto1));
        oto_k = standart_kargo_olustur(oto1, "G", "A", "Istanbul", "Ankara",
                                       3.0, 450.0, ONCELIK_NORMAL, DURUM_BEKLEMEDE,
                                       sys->sonraki_kayit_sirasi++, 1);
        assert(sistem_kargo_ekle(sys, oto_k, EKLE_SONA, 0) == 1);
        assert(sistem_kargo_sil(sys, oto1) == 1);
        sistem_otomatik_takip_no_uret(sys, oto2, sizeof(oto2));
        assert(strcmp(oto1, oto2) != 0);
        assert(sistem_geri_al(sys, undo_msg, sizeof(undo_msg)) == 1);
        assert(hash_ara(sys->hash_tablosu, oto1) == oto_k);
    }

    assert(sistem_kargo_sil(sys, "TRK-UNDO1") == 1);
    assert(yigit_peek(sys->islem_yigiti) != NULL);
    if (kuyruk_peek(sys->teslimat_kuyrugu) != NULL) {
        assert(sistem_teslim_et(sys) != NULL);
    }
    sistem_yok_et(sys);

    /* Yardimci Turkce metin katlama ve kirpma dogrulamalari */
    {
        char buf[32] = "  Deneme, Test  ";
        metin_bosluk_kirp(buf);
        assert(strcmp(buf, "Deneme, Test") == 0);
        metin_virgul_temizle(buf);
        assert(strcmp(buf, "Deneme  Test") == 0);
        assert(metin_icerir_turkce_duyarsiz("Ay\xc5\x9f" "e Kaya", "ayse") == 1);
        assert(metin_esit_turkce_duyarsiz("\xc4\xb0stanbul", "istanbul") == 1);
    }

    /* Eksik CSV dosyalarinda sistem cokmeden uyari bayraklarini set etmeli */
    sys = sistem_olustur("veri/yok_rota.csv", "veri/yok_kargo.csv");
    assert(sys != NULL && sys->rota_dosya_eksik == 1 && sys->kargo_dosya_eksik == 1);
    sistem_yok_et(sys);

    TEST_BITIR();
}

int main(void) {
    konsol_utf8_ayarla();
    printf("============================================================\n");
    printf("   BLG203 KARGO DAGITIM SISTEMI (FINAL v1.0) BIRIM TESTLERI\n");
    printf("============================================================\n");

    test_oop_ve_arayuz();
    test_bagli_liste();
    test_hash_tablosu_ve_rehashing();
    test_min_heap_oncelik_kuyrugu();
    test_graf_dijkstra_ve_mst();
    test_trie_ve_4_siralama_algoritmasi();
    test_dosya_okuma_yazma_ve_kaydetme();
    test_v9_liste_yigit_kuyruk_bst_bfs_dfs_ikili_arama();

    printf("------------------------------------------------------------\n");
    printf("TUM TESTLER BASARIYLA TAMAMLANDI (%d/8 test paketi gecti).\n", gecen_test);
    printf("============================================================\n");
#ifdef BELLEK_DENETIM
    if (!bellek_rapor_yazdir()) {
        fprintf(stderr, "[KRITIK] Bellek sizintisi tespit edildi!\n");
        return 1;
    }
#endif
    return 0;
}
