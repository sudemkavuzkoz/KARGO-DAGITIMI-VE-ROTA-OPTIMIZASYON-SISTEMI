#include "siralama.h"
#include "hash_tablosu.h"
#include "oncelik_kuyrugu.h"
#include "trie.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

double yuksek_cozunurluk_ms(void) {
#ifdef _WIN32
    static LARGE_INTEGER frekans;
    static int baslatildi = 0;
    LARGE_INTEGER sayac;
    if (!baslatildi) {
        QueryPerformanceFrequency(&frekans);
        baslatildi = 1;
    }
    QueryPerformanceCounter(&sayac);
    return ((double)sayac.QuadPart * 1000.0) / (double)frekans.QuadPart;
#else
    return ((double)clock() * 1000.0) / (double)CLOCKS_PER_SEC;
#endif
}

static int metin_karsilastir_duyarsiz(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        unsigned char ca = (unsigned char)tolower((unsigned char)*a);
        unsigned char cb = (unsigned char)tolower((unsigned char)*b);
        if (ca != cb) {
            return (ca < cb) ? -1 : 1;
        }
        a++;
        b++;
    }
    if (*a == '\0' && *b == '\0') return 0;
    return (*a == '\0') ? -1 : 1;
}

static int kargo_karsilastir(const Kargo *a, const Kargo *b, SiralaKriter kriter,
                             SiralaMetrik *metrik) {
    if (metrik != NULL) {
        metrik->karsilastirma_sayisi++;
    }

    switch (kriter) {
        case SIRALA_UCRET_ARTAN: {
            double ua = kargo_ucret_hesapla(a);
            double ub = kargo_ucret_hesapla(b);
            if (ua < ub) return -1;
            if (ua > ub) return 1;
            return (a->kayit_sirasi < b->kayit_sirasi) ? -1 : (a->kayit_sirasi > b->kayit_sirasi);
        }
        case SIRALA_UCRET_AZALAN: {
            double ua = kargo_ucret_hesapla(a);
            double ub = kargo_ucret_hesapla(b);
            if (ua > ub) return -1;
            if (ua < ub) return 1;
            return (a->kayit_sirasi < b->kayit_sirasi) ? -1 : (a->kayit_sirasi > b->kayit_sirasi);
        }
        case SIRALA_AGIRLIK_ARTAN: {
            if (a->agirlik_kg < b->agirlik_kg) return -1;
            if (a->agirlik_kg > b->agirlik_kg) return 1;
            return 0;
        }
        case SIRALA_ONCELIK_ARTAN: {
            if (a->oncelik != b->oncelik) {
                return (int)a->oncelik - (int)b->oncelik;
            }
            return (a->kayit_sirasi < b->kayit_sirasi) ? -1 : (a->kayit_sirasi > b->kayit_sirasi);
        }
        case SIRALA_TAKIP_NO_ARTAN:
        default:
            return metin_karsilastir_duyarsiz(a->takip_no, b->takip_no);
    }
}

static void metrik_sifirla(SiralaMetrik *m) {
    if (m != NULL) {
        m->sure_ms = 0.0;
        m->karsilastirma_sayisi = 0;
        m->tasima_sayisi = 0;
    }
}

static void takas(Kargo **a, Kargo **b, SiralaMetrik *m) {
    Kargo *tmp = *a;
    *a = *b;
    *b = tmp;
    if (m != NULL) {
        m->tasima_sayisi += 3;
    }
}

Kargo **bagli_liste_diziye_kopyala(const BagliListe *liste, size_t *out_boyut) {
    Kargo **dizi;
    ListeDugum *gecici;
    size_t i = 0;

    if (out_boyut != NULL) {
        *out_boyut = 0;
    }
    if (liste == NULL || liste->boyut == 0) {
        return NULL;
    }

    dizi = (Kargo **)malloc(liste->boyut * sizeof(Kargo *));
    if (dizi == NULL) {
        return NULL;
    }

    gecici = liste->bas;
    while (gecici != NULL && i < liste->boyut) {
        dizi[i++] = gecici->veri;
        gecici = gecici->sonraki;
    }

    if (out_boyut != NULL) {
        *out_boyut = i;
    }
    return dizi;
}

/* =========================================================================
 * 1. Insertion Sort: O(n^2)
 * ========================================================================= */

void siralama_insertion_sort(Kargo **dizi, size_t n, SiralaKriter kriter, SiralaMetrik *metrik) {
    double bas_ms = yuksek_cozunurluk_ms();
    size_t i;

    metrik_sifirla(metrik);
    if (dizi == NULL || n < 2) {
        if (metrik != NULL) metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
        return;
    }

    for (i = 1; i < n; i++) {
        Kargo *anahtar = dizi[i];
        size_t j = i;
        while (j > 0 && kargo_karsilastir(dizi[j - 1], anahtar, kriter, metrik) > 0) {
            dizi[j] = dizi[j - 1];
            if (metrik != NULL) metrik->tasima_sayisi++;
            j--;
        }
        dizi[j] = anahtar;
        if (metrik != NULL) metrik->tasima_sayisi++;
    }

    if (metrik != NULL) {
        metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
    }
}

/* =========================================================================
 * 2. QuickSort (Median-of-Three + Kuyruk Ozyineleme Optimizasyonu): O(n log n)
 * ========================================================================= */

static void quicksort_ic(Kargo **dizi, size_t sol, size_t sag,
                         SiralaKriter kriter, SiralaMetrik *metrik) {
    while (sol < sag) {
        size_t orta = sol + (sag - sol) / 2;
        size_t i = sol;
        size_t j = sag;
        Kargo *pivot;

        if (kargo_karsilastir(dizi[sol], dizi[orta], kriter, metrik) > 0) {
            takas(&dizi[sol], &dizi[orta], metrik);
        }
        if (kargo_karsilastir(dizi[sol], dizi[sag], kriter, metrik) > 0) {
            takas(&dizi[sol], &dizi[sag], metrik);
        }
        if (kargo_karsilastir(dizi[orta], dizi[sag], kriter, metrik) > 0) {
            takas(&dizi[orta], &dizi[sag], metrik);
        }

        pivot = dizi[orta];

        while (i <= j) {
            while (kargo_karsilastir(dizi[i], pivot, kriter, metrik) < 0) {
                i++;
            }
            while (kargo_karsilastir(dizi[j], pivot, kriter, metrik) > 0) {
                if (j == 0) break;
                j--;
            }
            if (i <= j) {
                if (i != j) {
                    takas(&dizi[i], &dizi[j], metrik);
                }
                i++;
                if (j == 0) {
                    break;
                }
                j--;
            }
        }

        /* Kucuk parcayi ozyinele, buyuk parcada donguyle devam et -> yigin derinligi O(log n) */
        if (i <= sag && j > sol) {
            if ((sag - i) > (j - sol)) {
                quicksort_ic(dizi, sol, j, kriter, metrik);
                sol = i;
            } else {
                quicksort_ic(dizi, i, sag, kriter, metrik);
                sag = j;
            }
        } else if (i <= sag) {
            sol = i;
        } else if (j > sol) {
            sag = j;
        } else {
            break;
        }
    }
}

void siralama_quicksort(Kargo **dizi, size_t n, SiralaKriter kriter, SiralaMetrik *metrik) {
    double bas_ms = yuksek_cozunurluk_ms();
    metrik_sifirla(metrik);
    if (dizi != NULL && n > 1) {
        quicksort_ic(dizi, 0, n - 1, kriter, metrik);
    }
    if (metrik != NULL) {
        metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
    }
}

/* =========================================================================
 * 3. MergeSort (Tek Tampon Bellek ile): O(n log n) En Kotu Durum Garantili
 * ========================================================================= */

static void mergesort_birlestir(Kargo **dizi, Kargo **tampon, size_t sol, size_t orta,
                                size_t sag, SiralaKriter kriter, SiralaMetrik *metrik) {
    size_t i = sol;
    size_t j = orta + 1;
    size_t k = sol;

    while (i <= orta && j <= sag) {
        if (kargo_karsilastir(dizi[i], dizi[j], kriter, metrik) <= 0) {
            tampon[k++] = dizi[i++];
        } else {
            tampon[k++] = dizi[j++];
        }
        if (metrik != NULL) metrik->tasima_sayisi++;
    }
    while (i <= orta) {
        tampon[k++] = dizi[i++];
        if (metrik != NULL) metrik->tasima_sayisi++;
    }
    while (j <= sag) {
        tampon[k++] = dizi[j++];
        if (metrik != NULL) metrik->tasima_sayisi++;
    }
    for (i = sol; i <= sag; i++) {
        dizi[i] = tampon[i];
        if (metrik != NULL) metrik->tasima_sayisi++;
    }
}

static void mergesort_ic(Kargo **dizi, Kargo **tampon, size_t sol, size_t sag,
                         SiralaKriter kriter, SiralaMetrik *metrik) {
    if (sol >= sag) {
        return;
    }
    {
        size_t orta = sol + (sag - sol) / 2;
        mergesort_ic(dizi, tampon, sol, orta, kriter, metrik);
        mergesort_ic(dizi, tampon, orta + 1, sag, kriter, metrik);
        mergesort_birlestir(dizi, tampon, sol, orta, sag, kriter, metrik);
    }
}

int siralama_mergesort(Kargo **dizi, size_t n, SiralaKriter kriter, SiralaMetrik *metrik) {
    double bas_ms = yuksek_cozunurluk_ms();
    Kargo **tampon;

    metrik_sifirla(metrik);
    if (dizi == NULL || n < 2) {
        if (metrik != NULL) metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
        return 1;
    }

    tampon = (Kargo **)malloc(n * sizeof(Kargo *));
    if (tampon == NULL) {
        return 0;
    }

    mergesort_ic(dizi, tampon, 0, n - 1, kriter, metrik);
    free(tampon);

    if (metrik != NULL) {
        metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
    }
    return 1;
}

/* =========================================================================
 * 4. HeapSort (Yerinde / In-Place Max-Heap): O(n log n)
 * ========================================================================= */

static void heapsort_asagi_indir(Kargo **dizi, size_t boyut, size_t kok,
                                 SiralaKriter kriter, SiralaMetrik *metrik) {
    for (;;) {
        size_t sol = 2 * kok + 1;
        size_t sag = 2 * kok + 2;
        size_t en_buyuk = kok;

        if (sol < boyut && kargo_karsilastir(dizi[sol], dizi[en_buyuk], kriter, metrik) > 0) {
            en_buyuk = sol;
        }
        if (sag < boyut && kargo_karsilastir(dizi[sag], dizi[en_buyuk], kriter, metrik) > 0) {
            en_buyuk = sag;
        }
        if (en_buyuk != kok) {
            takas(&dizi[kok], &dizi[en_buyuk], metrik);
            kok = en_buyuk;
        } else {
            break;
        }
    }
}

void siralama_heapsort(Kargo **dizi, size_t n, SiralaKriter kriter, SiralaMetrik *metrik) {
    double bas_ms = yuksek_cozunurluk_ms();
    size_t i;

    metrik_sifirla(metrik);
    if (dizi == NULL || n < 2) {
        if (metrik != NULL) metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
        return;
    }

    for (i = n / 2; i > 0; i--) {
        heapsort_asagi_indir(dizi, n, i - 1, kriter, metrik);
    }

    for (i = n - 1; i > 0; i--) {
        takas(&dizi[0], &dizi[i], metrik);
        heapsort_asagi_indir(dizi, i, 0, kriter, metrik);
    }

    if (metrik != NULL) {
        metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
    }
}

/* =========================================================================
 * Ikili Arama (Binary Search)
 * ========================================================================= */

long siralama_ikili_arama_takip_no(Kargo *const *sirali, size_t n, const char *takip_no, SiralaMetrik *metrik) {
    double bas_ms = yuksek_cozunurluk_ms();
    size_t alt = 0;
    size_t ust = n;

    metrik_sifirla(metrik);
    if (sirali == NULL || takip_no == NULL) {
        if (metrik != NULL) metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
        return -1;
    }

    /* [alt, ust) araliginda orta elemani kiyasla; her adimda aralik yariya iner */
    while (alt < ust) {
        size_t orta = alt + (ust - alt) / 2;
        int c = metin_karsilastir_duyarsiz(takip_no, sirali[orta]->takip_no);
        if (metrik != NULL) {
            metrik->karsilastirma_sayisi++;
        }
        if (c == 0) {
            if (metrik != NULL) metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
            return (long)orta;
        }
        if (c < 0) {
            ust = orta;
        } else {
            alt = orta + 1;
        }
    }
    if (metrik != NULL) metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
    return -1;
}

size_t siralama_ikili_arama_ucret_alt_sinir(Kargo *const *sirali, size_t n, double ucret, SiralaMetrik *metrik) {
    double bas_ms = yuksek_cozunurluk_ms();
    size_t alt = 0;
    size_t ust = n;

    metrik_sifirla(metrik);
    if (sirali == NULL) {
        if (metrik != NULL) metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
        return 0;
    }
    while (alt < ust) {
        size_t orta = alt + (ust - alt) / 2;
        if (metrik != NULL) {
            metrik->karsilastirma_sayisi++;
        }
        if (kargo_ucret_hesapla(sirali[orta]) < ucret) {
            alt = orta + 1;
        } else {
            ust = orta;
        }
    }
    if (metrik != NULL) metrik->sure_ms = yuksek_cozunurluk_ms() - bas_ms;
    return alt;
}

/* =========================================================================
 * Deneysel Performans Testi: 1.000 / 10.000 / 100.000 Kayit
 * ========================================================================= */

static unsigned long lcg_rastgele(unsigned long *durum) {
    *durum = (*durum * 1664525UL + 1013904223UL) & 0xFFFFFFFFUL;
    return *durum;
}

static Kargo **sentetik_kargo_seti_olustur(size_t n) {
    static const char *SEHIRLER[] = {
        "Istanbul", "Ankara", "Izmir", "Bursa", "Antalya",
        "Konya", "Adana", "Eskisehir", "Kayseri", "Gaziantep", "Samsun"
    };
    static const char *ISIMLER[] = {
        "Ahmet", "Ayse", "Mehmet", "Elif", "Can", "Zeynep",
        "Burak", "Selin", "Emre", "Ece", "Kaan", "Irem"
    };
    static const char *SOYISIMLER[] = {
        "Yilmaz", "Kaya", "Demir", "Celik", "Sahin", "Aydin",
        "Arslan", "Kilic", "Kara", "Kurt", "Polat", "Acar"
    };
    Kargo **set = (Kargo **)malloc(n * sizeof(Kargo *));
    unsigned long rng = 20261121UL;
    size_t i;

    if (set == NULL) {
        return NULL;
    }

    for (i = 0; i < n; i++) {
        char takip[24];
        char gonderici[64];
        char alici[64];
        unsigned long r1 = lcg_rastgele(&rng);
        unsigned long r2 = lcg_rastgele(&rng);
        unsigned long r3 = lcg_rastgele(&rng);
        const char *kaynak = SEHIRLER[r1 % 11];
        const char *hedef = SEHIRLER[(r1 + 1 + (r2 % 10)) % 11];
        double agirlik = 0.5 + (double)(r2 % 350) / 10.0;
        double mesafe = 120.0 + (double)(r3 % 900);
        OncelikSeviyesi onc = (OncelikSeviyesi)(1 + (r3 % 3));
        int tip = (int)(r1 % 3);

        snprintf(takip, sizeof(takip), "BND%06zu", i + 1);
        snprintf(gonderici, sizeof(gonderici), "%s %s", ISIMLER[r1 % 12], SOYISIMLER[r2 % 12]);
        snprintf(alici, sizeof(alici), "%s %s %lu",
                 ISIMLER[r2 % 12], SOYISIMLER[r3 % 12], r3 % 500);

        if (tip == 0) {
            set[i] = standart_kargo_olustur(takip, gonderici, alici, kaynak, hedef,
                                            agirlik, mesafe, onc, DURUM_BEKLEMEDE,
                                            (unsigned long)(i + 1), (int)(r2 % 2));
        } else if (tip == 1) {
            set[i] = ekspres_kargo_olustur(takip, gonderici, alici, kaynak, hedef,
                                           agirlik, mesafe, onc, DURUM_BEKLEMEDE,
                                           (unsigned long)(i + 1), 1.5 + (double)(r2 % 10) / 10.0, 24);
        } else {
            set[i] = kirilabilir_kargo_olustur(takip, gonderici, alici, kaynak, hedef,
                                               agirlik, mesafe, onc, DURUM_BEKLEMEDE,
                                               (unsigned long)(i + 1), 2.0 + (double)(r3 % 4), (int)(r1 % 2));
        }

        if (set[i] == NULL) {
            size_t j;
            for (j = 0; j < i; j++) kargo_yok_et(set[j]);
            free(set);
            return NULL;
        }
    }

    /* Takip no ve bellek yerlesimi sirasindan bagimsiz olmasi icin karistir */
    for (i = n - 1; i > 0; i--) {
        size_t j = (size_t)(lcg_rastgele(&rng) % (i + 1));
        Kargo *tmp = set[i];
        set[i] = set[j];
        set[j] = tmp;
    }

    return set;
}

int performans_deneyi_calistir(const char *cikti_csv_yolu, int insertion_100k_dahil) {
    static const size_t OLCEKLER[3] = {1000, 10000, 100000};
    FILE *csv_fp = NULL;
    size_t s_idx;

    if (cikti_csv_yolu != NULL) {
        csv_fp = fopen(cikti_csv_yolu, "w");
        if (csv_fp != NULL) {
            fprintf(csv_fp, "Olcek,Kategori,Algoritma,SureMs,Karsilastirma,Tasima,EkBilgi\n");
        }
    }

    printf("\n==============================================================================\n");
    printf("   DENEYSEL PERFORMANS ANALIZI VE KARMASIKLIK OLCUMU (1k / 10k / 100k)\n");
    printf("==============================================================================\n");

    for (s_idx = 0; s_idx < 3; s_idx++) {
        size_t n = OLCEKLER[s_idx];
        Kargo **ana_set = sentetik_kargo_seti_olustur(n);
        Kargo **calisma = (Kargo **)malloc(n * sizeof(Kargo *));
        SiralaMetrik m_ins;
        SiralaMetrik m_quick;
        SiralaMetrik m_merge;
        SiralaMetrik m_heap;

        BagliListe *bl;
        HashTablosu *ht;
        OncelikKuyrugu *pq;
        Trie *tr;
        double t0;
        double t_liste_ekle, t_liste_ara;
        double t_hash_ekle, t_hash_ara, t_ikili_ara;
        double t_heap_tum, t_trie_ekle, t_trie_ara;
        size_t i;
        size_t sorgu_say = 500;
        volatile unsigned long dogrulama = 0;

        if (ana_set == NULL || calisma == NULL) {
            free(calisma);
            if (ana_set != NULL) {
                for (i = 0; i < n; i++) kargo_yok_et(ana_set[i]);
                free(ana_set);
            }
            if (csv_fp != NULL) fclose(csv_fp);
            return 0;
        }

        printf("\n--- [OLCEK N = %zu KAYIT] ---\n", n);

        /* 1. Siralama Algoritmalari Karsilastirmasi (Kriter: Ucret Artan) */
        if (n <= 10000 || insertion_100k_dahil) {
            memcpy(calisma, ana_set, n * sizeof(Kargo *));
            siralama_insertion_sort(calisma, n, SIRALA_UCRET_ARTAN, &m_ins);
        } else {
            metrik_sifirla(&m_ins);
            m_ins.sure_ms = -1.0;
        }

        memcpy(calisma, ana_set, n * sizeof(Kargo *));
        siralama_quicksort(calisma, n, SIRALA_UCRET_ARTAN, &m_quick);

        memcpy(calisma, ana_set, n * sizeof(Kargo *));
        siralama_mergesort(calisma, n, SIRALA_UCRET_ARTAN, &m_merge);

        memcpy(calisma, ana_set, n * sizeof(Kargo *));
        siralama_heapsort(calisma, n, SIRALA_UCRET_ARTAN, &m_heap);

        printf("  [Siralama Karsilastirmasi - Kriter: Ucret Artan]\n");
        if (m_ins.sure_ms >= 0.0) {
            printf("    InsertionSort O(n^2)     : %9.3f ms | Karsilastirma: %12llu | Tasima: %llu\n",
                   m_ins.sure_ms, m_ins.karsilastirma_sayisi, m_ins.tasima_sayisi);
        } else {
            printf("    InsertionSort O(n^2)     :   Atlandi (N=100k icin ~O(n^2) milyar islem)\n");
        }
        printf("    QuickSort     O(n log n) : %9.3f ms | Karsilastirma: %12llu | Tasima: %llu\n",
               m_quick.sure_ms, m_quick.karsilastirma_sayisi, m_quick.tasima_sayisi);
        printf("    MergeSort     O(n log n) : %9.3f ms | Karsilastirma: %12llu | Tasima: %llu\n",
               m_merge.sure_ms, m_merge.karsilastirma_sayisi, m_merge.tasima_sayisi);
        printf("    HeapSort      O(n log n) : %9.3f ms | Karsilastirma: %12llu | Tasima: %llu\n",
               m_heap.sure_ms, m_heap.karsilastirma_sayisi, m_heap.tasima_sayisi);

        /* 2. Veri Yapisi Ekleme ve Arama Olcumleri */
        bl = bagli_liste_olustur();
        t0 = yuksek_cozunurluk_ms();
        for (i = 0; i < n; i++) bagli_liste_ekle_sona(bl, ana_set[i]);
        t_liste_ekle = yuksek_cozunurluk_ms() - t0;

        t0 = yuksek_cozunurluk_ms();
        for (i = 0; i < sorgu_say; i++) {
            size_t idx = (i * (n / sorgu_say)) % n;
            Kargo *b = bagli_liste_ara(bl, ana_set[idx]->takip_no);
            if (b != NULL) dogrulama += b->kayit_sirasi;
        }
        t_liste_ara = yuksek_cozunurluk_ms() - t0;

        ht = hash_olustur(101); /* Rehashing performansini gostermek icin 101'den baslar */
        t0 = yuksek_cozunurluk_ms();
        for (i = 0; i < n; i++) hash_ekle(ht, ana_set[i]);
        t_hash_ekle = yuksek_cozunurluk_ms() - t0;

        t0 = yuksek_cozunurluk_ms();
        for (i = 0; i < sorgu_say; i++) {
            size_t idx = (i * (n / sorgu_say)) % n;
            Kargo *b = hash_ara(ht, ana_set[idx]->takip_no);
            if (b != NULL) dogrulama += b->kayit_sirasi;
        }
        t_hash_ara = yuksek_cozunurluk_ms() - t0;

        /* Ikili arama: once takip no'ya gore sirala (MergeSort), sonra 500 sorgu O(log n) */
        {
            SiralaMetrik m_hazirlik;
            memcpy(calisma, ana_set, n * sizeof(Kargo *));
            siralama_mergesort(calisma, n, SIRALA_TAKIP_NO_ARTAN, &m_hazirlik);
        }
        t0 = yuksek_cozunurluk_ms();
        for (i = 0; i < sorgu_say; i++) {
            size_t idx = (i * (n / sorgu_say)) % n;
            long bulunan = siralama_ikili_arama_takip_no(calisma, n, ana_set[idx]->takip_no, NULL);
            if (bulunan >= 0) dogrulama += (unsigned long)calisma[bulunan]->kayit_sirasi;
        }
        t_ikili_ara = yuksek_cozunurluk_ms() - t0;

        pq = heap_olustur(64);
        t0 = yuksek_cozunurluk_ms();
        for (i = 0; i < n; i++) {
            heap_ekle_hizli(pq, ana_set[i]);
        }
        while (pq->boyut > 0) {
            Kargo *c = heap_en_oncelikli_cikar(pq);
            if (c != NULL) dogrulama += c->kayit_sirasi;
        }
        t_heap_tum = yuksek_cozunurluk_ms() - t0;

        tr = trie_olustur();
        t0 = yuksek_cozunurluk_ms();
        for (i = 0; i < n; i++) trie_ekle(tr, ana_set[i]->alici, ana_set[i]);
        t_trie_ekle = yuksek_cozunurluk_ms() - t0;

        t0 = yuksek_cozunurluk_ms();
        for (i = 0; i < sorgu_say; i++) {
            Kargo *bul[8];
            dogrulama += (unsigned long)trie_on_ek_ara(tr, "Ahm", bul, 8);
        }
        t_trie_ara = yuksek_cozunurluk_ms() - t0;

        printf("  [Veri Yapilari - %zu Kayit & %zu Arama Sorgusu]\n", n, sorgu_say);
        printf("    BagliListe Ekleme O(1): %7.3f ms | %zu Arama O(n): %9.3f ms\n",
               t_liste_ekle, sorgu_say, t_liste_ara);
        printf("    HashTablo  Ekleme O(1): %7.3f ms | %zu Arama O(1): %9.3f ms (Kova: %zu, Rehash: %zu)\n",
               t_hash_ekle, sorgu_say, t_hash_ara, ht->kapasite, ht->rehash_sayisi);
        printf("    IkiliArama (sirali dizi): %zu Arama O(log n): %9.3f ms\n", sorgu_say, t_ikili_ara);
        printf("    Min-Heap   Ekle+Cikar : %7.3f ms | Trie Ekle: %7.3f ms | %zu Onek Arama: %7.3f ms (Dugum: %zu)\n",
               t_heap_tum, t_trie_ekle, sorgu_say, t_trie_ara, tr->dugum_sayisi);
        (void)dogrulama;

        if (csv_fp != NULL) {
            if (m_ins.sure_ms >= 0.0) {
                fprintf(csv_fp, "%zu,Siralama,InsertionSort,%.4f,%llu,%llu,O(n^2)\n",
                        n, m_ins.sure_ms, m_ins.karsilastirma_sayisi, m_ins.tasima_sayisi);
            }
            fprintf(csv_fp, "%zu,Siralama,QuickSort,%.4f,%llu,%llu,O(n log n)\n",
                    n, m_quick.sure_ms, m_quick.karsilastirma_sayisi, m_quick.tasima_sayisi);
            fprintf(csv_fp, "%zu,Siralama,MergeSort,%.4f,%llu,%llu,O(n log n)\n",
                    n, m_merge.sure_ms, m_merge.karsilastirma_sayisi, m_merge.tasima_sayisi);
            fprintf(csv_fp, "%zu,Siralama,HeapSort,%.4f,%llu,%llu,O(n log n)\n",
                    n, m_heap.sure_ms, m_heap.karsilastirma_sayisi, m_heap.tasima_sayisi);
            fprintf(csv_fp, "%zu,Arama,BagliListe_Arama_500,%.4f,0,0,O(n)\n", n, t_liste_ara);
            fprintf(csv_fp, "%zu,Arama,HashTablosu_Arama_500,%.4f,0,0,Kova=%zu Rehash=%zu\n",
                    n, t_hash_ara, ht->kapasite, ht->rehash_sayisi);
            fprintf(csv_fp, "%zu,Arama,IkiliArama_500,%.4f,0,0,O(log n)\n", n, t_ikili_ara);
            fprintf(csv_fp, "%zu,Ekleme,HashTablosu_Ekle,%.4f,0,0,Rehash=%zu\n", n, t_hash_ekle, ht->rehash_sayisi);
            fprintf(csv_fp, "%zu,Ekleme,BagliListe_Ekle,%.4f,0,0,O(1)\n", n, t_liste_ekle);
            fprintf(csv_fp, "%zu,Kuyruk,MinHeap_EkleVeCikar,%.4f,0,0,O(n log n)\n", n, t_heap_tum);
            fprintf(csv_fp, "%zu,Trie,Trie_Ekle,%.4f,0,0,Dugum=%zu\n", n, t_trie_ekle, tr->dugum_sayisi);
            fprintf(csv_fp, "%zu,Trie,Trie_Arama_500,%.4f,0,0,O(L)\n", n, t_trie_ara);
        }

        trie_yok_et(tr);
        heap_yok_et(pq);
        hash_yok_et(ht);
        bagli_liste_yok_et(bl, 0);
        free(calisma);
        for (i = 0; i < n; i++) {
            kargo_yok_et(ana_set[i]);
        }
        free(ana_set);
    }

    if (csv_fp != NULL) {
        fclose(csv_fp);
        printf("\n[BASARILI] Deneysel olcum sonuclari '%s' dosyasina kaydedildi.\n",
               cikti_csv_yolu);
    }
    return 1;
}
