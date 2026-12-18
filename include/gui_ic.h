#ifndef GUI_IC_H
#define GUI_IC_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <windows.h>
#include <commctrl.h>

#include "sistem.h"

/* Modern Akademik Kurumsal Renk Paleti (Rumeli Bordo + Slate Navy) */
#define RENK_SIDEBAR_BG       RGB(24, 34, 48)
#define RENK_SIDEBAR_HOVER    RGB(38, 52, 74)
#define RENK_BORDO            RGB(139, 30, 36)
#define RENK_BORDO_KOYU       RGB(108, 20, 26)
#define RENK_TEAL             RGB(15, 118, 110)
#define RENK_MAVI             RGB(3, 105, 161)
#define RENK_ZUMRUT           RGB(5, 150, 105)
#define RENK_TURUNCU          RGB(217, 119, 6)
#define RENK_KIRMIZI          RGB(220, 38, 38)
#define RENK_MOR              RGB(109, 40, 217)
#define RENK_ARKA_PLAN        RGB(241, 245, 249)
#define RENK_KART_BG          RGB(255, 255, 255)
#define RENK_KENARLIK         RGB(226, 232, 240)
#define RENK_METIN_KOYU       RGB(15, 23, 42)
#define RENK_METIN_GRI        RGB(100, 116, 139)
#define RENK_STATUS_BG        RGB(226, 232, 240)

#define GUI_SEKME_SAYISI      6
#define MAX_PERF_SATIR        48

/* Performans CSV olcum kaydi (Tab 5 grafik ve tablo icin) */
typedef struct GuiPerfSatir {
    size_t kayit_sayisi;
    char algoritma[48];
    double sure_ms;
    unsigned long long karsilastirma;
    unsigned long long tasima;
    char notlar[96];
} GuiPerfSatir;

/* Kontrol kimlikleri */
enum {
    ID_NAV_BASE = 1000, /* 1000 .. 1005 */

    ID_HDR_YENILE = 1020,
    ID_HDR_KAYDET = 1021,

    /* Tab 0: Genel Bakis & Kargo Listesi */
    ID_T0_KPI_PANEL = 1100,
    ID_T0_ARAMA_MOD = 1101,
    ID_T0_ARAMA_KUTU = 1102,
    ID_T0_BTN_ARA = 1103,
    ID_T0_BTN_SIFIRLA = 1104,
    ID_T0_BTN_SIL = 1105,
    ID_T0_BTN_ROTA = 1106,
    ID_T0_BTN_GERI_AL = 1109,
    ID_T0_LISTE = 1107,
    ID_T0_BILGI = 1108,

    /* Tab 1: Yeni Kargo & Min-Heap & Kuyruk/Yigit */
    ID_T1_TAKIP = 1200,
    ID_T1_TIP = 1201,
    ID_T1_GONDERICI = 1202,
    ID_T1_ALICI = 1203,
    ID_T1_KAYNAK = 1204,
    ID_T1_HEDEF = 1205,
    ID_T1_AGIRLIK = 1206,
    ID_T1_ONCELIK = 1207,
    ID_T1_KONUM = 1218,
    ID_T1_EK1_LBL = 1208,
    ID_T1_EK1 = 1209,
    ID_T1_EK2_LBL = 1210,
    ID_T1_EK2 = 1211,
    ID_T1_BTN_EKLE = 1212,
    ID_T1_EKLE_CIKTI = 1213,
    ID_T1_TEPE_PANEL = 1214,
    ID_T1_BTN_CIKAR = 1215,
    ID_T1_BTN_TESLIM = 1219,
    ID_T1_BTN_UNDO = 1220,
    ID_T1_HEAP_LISTE = 1216,
    ID_T1_DAGITIM_LOG = 1217,

    /* Tab 2: Graf Harita, Dijkstra, MST, BFS & DFS */
    ID_T2_MAP_CANVAS = 1300,
    ID_T2_DIJ_BAS = 1301,
    ID_T2_DIJ_VAR = 1302,
    ID_T2_BTN_DIJKSTRA = 1303,
    ID_T2_PRIM_BAS = 1304,
    ID_T2_BTN_KRUSKAL = 1305,
    ID_T2_BTN_PRIM = 1306,
    ID_T2_BTN_BFS = 1314,
    ID_T2_BTN_DFS = 1315,
    ID_T2_SEHIR1 = 1307,
    ID_T2_SEHIR2 = 1308,
    ID_T2_MESAFE = 1309,
    ID_T2_BTN_SEHIR_EKLE = 1310,
    ID_T2_BTN_ROTA_EKLE = 1311,
    ID_T2_BTN_ROTA_SIL = 1312,
    ID_T2_SONUC_CIKTI = 1313,

    /* Tab 3: Agac, BST & Hash Gorsellestirici */
    ID_T3_BTN_HEAP = 1400,
    ID_T3_BTN_ALICI_TRIE = 1401,
    ID_T3_BTN_SEHIR_TRIE = 1402,
    ID_T3_BTN_HASH = 1403,
    ID_T3_BTN_BST = 1407,
    ID_T3_ONEK_KUTU = 1404,
    ID_T3_BTN_VURGULA = 1405,
    ID_T3_CANVAS = 1406,

    /* Tab 4: Siralama & Performans */
    ID_T4_ALGO = 1500,
    ID_T4_KRITER = 1501,
    ID_T4_BTN_SIRALA = 1502,
    ID_T4_BTN_DENEY = 1503,
    ID_T4_BTN_CSV_YUKLE = 1504,
    ID_T4_SIRALA_SONUC = 1505,
    ID_T4_GRAFIK_CANVAS = 1506,
    ID_T4_PERF_LISTE = 1507,

    /* Tab 5: IRaporlanabilir & Sistem */
    ID_T5_TAKIP = 1600,
    ID_T5_BTN_KARGO_RAPOR = 1601,
    ID_T5_BTN_GRAF_RAPOR = 1602,
    ID_T5_RAPOR_CIKTI = 1603,
    ID_T5_SISTEM_PANEL = 1604
};

/* Paylasilan ana GUI durumu */
typedef struct GuiDurum {
    KargoSistemi *sys;
    HWND ana_pencere;
    int aktif_sekme;
    int hover_nav;

    /* GDI Font ve Fircalar */
    HFONT font_baslik;
    HFONT font_altbaslik;
    HFONT font_kart_baslik;
    HFONT font_normal;
    HFONT font_kalin;
    HFONT font_kucuk;
    HFONT font_mono;
    HBRUSH firca_arka;
    HBRUSH firca_beyaz;
    HBRUSH firca_sidebar;
    HBRUSH firca_status;

    /* Kontrol gruplari */
    HWND nav_butonlar[GUI_SEKME_SAYISI];
    HWND hdr_yenile;
    HWND hdr_kaydet;
    HWND alt_durum;

    /* Tab 0 kontrolleri */
    HWND t0_kpi_panel;
    HWND t0_arama_mod;
    HWND t0_arama_kutu;
    HWND t0_btn_ara;
    HWND t0_btn_sifirla;
    HWND t0_btn_sil;
    HWND t0_btn_rota;
    HWND t0_btn_geri_al;
    HWND t0_liste;
    HWND t0_bilgi;

    /* Tab 1 kontrolleri */
    HWND t1_sol_kutu;
    HWND t1_sag_kutu;
    HWND t1_takip_lbl, t1_takip;
    HWND t1_tip_lbl, t1_tip;
    HWND t1_gond_lbl, t1_gond;
    HWND t1_alici_lbl, t1_alici;
    HWND t1_kaynak_lbl, t1_kaynak;
    HWND t1_hedef_lbl, t1_hedef;
    HWND t1_agirlik_lbl, t1_agirlik;
    HWND t1_oncelik_lbl, t1_oncelik;
    HWND t1_konum_lbl, t1_konum;
    HWND t1_ek1_lbl, t1_ek1;
    HWND t1_ek2_lbl, t1_ek2;
    HWND t1_btn_ekle;
    HWND t1_ekle_cikti;
    HWND t1_tepe_panel;
    HWND t1_btn_cikar;
    HWND t1_btn_teslim;
    HWND t1_btn_undo;
    HWND t1_heap_liste;
    HWND t1_dagitim_log;

    /* Tab 2 kontrolleri */
    HWND t2_map_canvas;
    HWND t2_sag_kutu;
    HWND t2_dij_bas_lbl, t2_dij_bas;
    HWND t2_dij_var_lbl, t2_dij_var;
    HWND t2_btn_dijkstra;
    HWND t2_prim_bas_lbl, t2_prim_bas;
    HWND t2_btn_kruskal;
    HWND t2_btn_prim;
    HWND t2_btn_bfs;
    HWND t2_btn_dfs;
    HWND t2_sehir1_lbl, t2_sehir1;
    HWND t2_sehir2_lbl, t2_sehir2;
    HWND t2_mesafe_lbl, t2_mesafe;
    HWND t2_btn_sehir_ekle;
    HWND t2_btn_rota_ekle;
    HWND t2_btn_rota_sil;
    HWND t2_sonuc_cikti;

    /* Tab 3 kontrolleri */
    HWND t3_btn_heap;
    HWND t3_btn_alici_trie;
    HWND t3_btn_sehir_trie;
    HWND t3_btn_hash;
    HWND t3_btn_bst;
    HWND t3_onek_lbl;
    HWND t3_onek_kutu;
    HWND t3_btn_vurgula;
    HWND t3_canvas;

    /* Tab 4 kontrolleri */
    HWND t4_ust_kutu;
    HWND t4_algo_lbl, t4_algo;
    HWND t4_kriter_lbl, t4_kriter;
    HWND t4_btn_sirala;
    HWND t4_btn_deney;
    HWND t4_btn_csv_yukle;
    HWND t4_sirala_sonuc;
    HWND t4_grafik_canvas;
    HWND t4_perf_liste;

    /* Tab 5 kontrolleri */
    HWND t5_sol_kutu;
    HWND t5_takip_lbl, t5_takip;
    HWND t5_btn_kargo_rapor;
    HWND t5_btn_graf_rapor;
    HWND t5_rapor_cikti;
    HWND t5_sistem_panel;

    /* Aktif harita ve gorsellestirme durumu */
    RotaSonucu aktif_rota;
    int aktif_rota_var;
    MstSonucu aktif_mst;
    int aktif_mst_var;
    char aktif_mst_algo[32];
    DolasimSonucu aktif_dolasim;
    int aktif_dolasim_var;
    char aktif_dolasim_algo[16];

    int gorsel_mod; /* 0: Heap, 1: Alici Trie, 2: Hedef Sehir Trie, 3: Hash, 4: Agirlik BST */
    char trie_vurgulanan_onek[64];
    char trie_alici_onek[64];
    char trie_sehir_onek[64];

    GuiPerfSatir perf_satirlar[MAX_PERF_SATIR];
    size_t perf_satir_sayisi;
    char son_durum_mesaji[640];
} GuiDurum;

/* UTF-8 <-> UTF-16 yardimcilari ve ortak GDI/etiket yardimcilari */
void gui_utf8_to_wide(const char *utf8, wchar_t *wbuf, int wcap);
void gui_wide_to_utf8(const wchar_t *wide, char *ubuf, int ucap);
void gui_yuvarlak_kutu_ciz(HDC hdc, RECT rc, COLORREF dolgu, COLORREF kenar, int yaricap);
void gui_metin_yaz_utf8(HDC hdc, RECT rc, const char *utf8, UINT format, COLORREF renk, HFONT font);
const char *gui_tip_adi(const Kargo *k);
const char *gui_oncelik_metin(OncelikSeviyesi oncelik);
const char *gui_durum_metin(KargoDurumu durum);

/* src/gui_gorsel.c icindeki ozel GDI cizim fonksiyonlari */
void gui_ciz_kpi_kartlari(HDC hdc, RECT alan, const GuiDurum *st);
void gui_ciz_tepe_kargo_karti(HDC hdc, RECT alan, const GuiDurum *st);
void gui_ciz_graf_harita(HDC hdc, RECT alan, const GuiDurum *st);
void gui_ciz_agac_ve_hash(HDC hdc, RECT alan, const GuiDurum *st);
void gui_ciz_performans_grafigi(HDC hdc, RECT alan, const GuiDurum *st);
void gui_ciz_sistem_ozeti(HDC hdc, RECT alan, const GuiDurum *st);

#endif /* GUI_IC_H */
