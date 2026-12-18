#ifndef SISTEM_H
#define SISTEM_H

#include "bagli_liste.h"
#include "bst.h"
#include "dosya_islemleri.h"
#include "graf.h"
#include "hash_tablosu.h"
#include "islem_yigiti.h"
#include "oncelik_kuyrugu.h"
#include "siralama.h"
#include "teslimat_kuyrugu.h"
#include "trie.h"

#define VARSAYILAN_ROTA_DOSYASI       "veri/rotalar.csv"
#define VARSAYILAN_KARGO_DOSYASI      "veri/kargolar.csv"
#define VARSAYILAN_PERFORMANS_DOSYASI "veri/performans_sonuclari.csv"
#define AZAMI_GERI_AL_ISLEMI          100

/**
 * Tum veri yapilarini ve algoritmalari koordine eden ana sistem yapisi (Final Surum v1.0).
 *
 *  Bagli Liste  : tum kargolarin ana deposu (nesne sahibi)
 *  Hash Tablosu : takip no -> kargo O(1)         | Min-Heap : bekleyen kargolarin oncelik sirasi
 *  Trie (x2)    : alici / hedef sehir onek arama | BST      : agirlik indeksi (aralik sorgusu)
 *  Kuyruk (FIFO): dagitimdaki arac yuku          | Yigit    : islem gecmisi (Geri Al / Undo)
 *  Graf         : sehir agi (Dijkstra, MST, BFS, DFS)
 */
typedef struct KargoSistemi {
    BagliListe *kargo_listesi;
    HashTablosu *hash_tablosu;
    OncelikKuyrugu *oncelik_kuyrugu;
    SehirGrafi *graf;
    Trie *alici_trie;
    Trie *sehir_trie;
    Bst *agirlik_bst;
    TeslimatKuyrugu *teslimat_kuyrugu;
    IslemYigiti *islem_yigiti;
    unsigned long sonraki_kayit_sirasi;
    int rota_dosya_eksik;
    int kargo_dosya_eksik;
    char rota_dosyasi[256];
    char kargo_dosyasi[256];
} KargoSistemi;

/* Bagli listeye ekleme konumu (Bolum 3: basa / sona / araya ekleme) */
typedef enum {
    EKLE_SONA = 0,
    EKLE_BASA = 1,
    EKLE_ARAYA = 2
} EklemeKonumu;

KargoSistemi *sistem_olustur(const char *rota_dosyasi, const char *kargo_dosyasi);
void sistem_calistir(KargoSistemi *sys);
void sistem_yok_et(KargoSistemi *sys);

/* --- Konsol ve GUI tarafindan ortak kullanilan is mantigi (tum veri yapilari senkron kalir) --- */

/* Kargoyu Liste + Hash + Trie(x2) + BST yapilarina, durumuna gore Min-Heap veya Teslimat Kuyruguna kaydeder. */
int sistem_kargo_yapilara_kaydet(KargoSistemi *sys, Kargo *kargo, EklemeKonumu konum, size_t indeks);
/* Kargoyu tum yapilardan cikarir (bellegi serbest BIRAKMAZ). */
void sistem_kargo_yapilardan_cikar(KargoSistemi *sys, Kargo *kargo);

/* Yeni kargo ekler ve islemi geri-al yigitina iter. Basarida 1 doner (nesnenin sahibi sistem olur). */
int sistem_kargo_ekle(KargoSistemi *sys, Kargo *kargo, EklemeKonumu konum, size_t indeks);
/* Hash tablosu ve geri-al gecmisiyle cakismayan otomatik takip numarasi uretir. */
void sistem_otomatik_takip_no_uret(const KargoSistemi *sys, char *tampon, size_t boyut);
/* Takip no ile kargoyu siler; nesne geri-al yigitinda saklanir (Geri Al ile geri gelebilir). */
int sistem_kargo_sil(KargoSistemi *sys, const char *takip_no);
/* Min-Heap'ten en oncelikli kargoyu cikarir, "Dagitimda" yapar ve Teslimat Kuyruguna ekler. */
Kargo *sistem_dagitima_cikar(KargoSistemi *sys);
/* Teslimat Kuyrugunun onundeki kargoyu teslim eder (dequeue, durum = Teslim Edildi). */
Kargo *sistem_teslim_et(KargoSistemi *sys);
/* Yigittaki son islemi geri alir; aciklayici mesaj yazar. Basarida 1 doner. */
int sistem_geri_al(KargoSistemi *sys, char *mesaj, size_t mesaj_boyutu);

#endif /* SISTEM_H */
