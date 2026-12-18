#include "gui.h"
#include "gui_ic.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const wchar_t *SINIF_ANA = L"BLG203AnaPencere";
static const wchar_t *SINIF_TUVAL = L"BLG203OzelTuval";

static const char *SEKME_BASLIKLARI[GUI_SEKME_SAYISI] = {
    "Genel Bakış ve Kargo Listesi",
    "Yeni Kargo ve Min-Heap Kuyruk",
    "Şehir Ağı, Dijkstra & MST Haritası",
    "Ağaç ve Hash Görselleştirme",
    "Sıralama ve 100k Performans Analizi",
    "IRaporlanabilir Arayüzü ve Sistem Özeti"
};

static const char *SEKME_ACIKLAMALARI[GUI_SEKME_SAYISI] = {
    "Bağlı Liste, Hash O(1), İkili Arama O(log n), Trie O(L), BST Ağırlık ve Geri Al (Stack)",
    "Başa/Sona/Araya Kargo Ekleme, Min-Heap Kuyruk, Teslimat Kuyruğu (FIFO) ve Yığıt Geri Al",
    "Türkiye Dağıtım Ağı: Dijkstra En Kısa Yol, Kruskal/Prim MST ve BFS/DFS Dolaşma",
    "Min-Heap, LCRS Trie, Ağırlık İkili Arama Ağacı (BST) ve Hash Kova/Zincir Çizimi",
    "InsertionSort, QuickSort, MergeSort, HeapSort + İkili Arama ve 1k-10k-100k Grafikleri",
    "IRaporlanabilir Arayüzü, Yığıt/Kuyruk/BST Bütünlüğü ve 0 Bayt Bellek Sızıntısı"
};

static const char *NAV_ETIKETLERI[GUI_SEKME_SAYISI] = {
    "  Genel Bakış & Liste",
    "  Kargo Ekle & Kuyruk",
    "  Graf Harita & Rotalar",
    "  Ağaç & Hash Çizimi",
    "  Sıralama & Analiz",
    "  Arayüz & Sistem Özeti"
};

const char *gui_tip_adi(const Kargo *k) {
    if (k == NULL) {
        return "Bilinmeyen Tip";
    }
    switch (k->tip) {
        case KARGO_TIP_STANDART:    return "Standart Kargo";
        case KARGO_TIP_EKSPRES:     return "Ekspres Kargo";
        case KARGO_TIP_KIRILABILIR: return "Kırılabilir Kargo";
        default:                    return "Bilinmeyen Tip";
    }
}

const char *gui_oncelik_metin(OncelikSeviyesi oncelik) {
    switch (oncelik) {
        case ONCELIK_ACIL:   return "Acil (1)";
        case ONCELIK_YUKSEK: return "Yüksek (2)";
        case ONCELIK_NORMAL: return "Normal (3)";
        default:             return "Tanımsız";
    }
}

const char *gui_durum_metin(KargoDurumu durum) {
    switch (durum) {
        case DURUM_BEKLEMEDE:     return "Beklemede";
        case DURUM_DAGITIMDA:     return "Dağıtımda";
        case DURUM_TESLIM_EDILDI: return "Teslim Edildi";
        case DURUM_IPTAL:         return "İptal";
        default:                  return "Bilinmiyor";
    }
}

/* --- UTF-8 / UTF-16 Donusturuculer ve GDI Yardimcilari --- */

void gui_utf8_to_wide(const char *utf8, wchar_t *wbuf, int wcap) {
    if (wbuf == NULL || wcap <= 0) {
        return;
    }
    if (utf8 == NULL || utf8[0] == '\0') {
        wbuf[0] = L'\0';
        return;
    }
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wbuf, wcap) == 0) {
        wbuf[0] = L'\0';
    }
}

void gui_wide_to_utf8(const wchar_t *wide, char *ubuf, int ucap) {
    if (ubuf == NULL || ucap <= 0) {
        return;
    }
    if (wide == NULL || wide[0] == L'\0') {
        ubuf[0] = '\0';
        return;
    }
    if (WideCharToMultiByte(CP_UTF8, 0, wide, -1, ubuf, ucap, NULL, NULL) == 0) {
        ubuf[0] = '\0';
    }
}

void gui_yuvarlak_kutu_ciz(HDC hdc, RECT rc, COLORREF dolgu, COLORREF kenar, int yaricap) {
    HBRUSH br = CreateSolidBrush(dolgu);
    HPEN pen = CreatePen(PS_SOLID, 1, kenar);
    HBRUSH old_b = (HBRUSH)SelectObject(hdc, br);
    HPEN old_p = (HPEN)SelectObject(hdc, pen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, yaricap, yaricap);
    SelectObject(hdc, old_p);
    SelectObject(hdc, old_b);
    DeleteObject(pen);
    DeleteObject(br);
}

void gui_metin_yaz_utf8(HDC hdc, RECT rc, const char *utf8, UINT format, COLORREF renk, HFONT font) {
    wchar_t wbuf[512];
    HFONT old_f = NULL;
    COLORREF old_c;
    int old_bk;

    gui_utf8_to_wide(utf8, wbuf, 512);
    if (font != NULL) {
        old_f = (HFONT)SelectObject(hdc, font);
    }
    old_c = SetTextColor(hdc, renk);
    old_bk = SetBkMode(hdc, TRANSPARENT);
    DrawTextW(hdc, wbuf, -1, &rc, format | DT_NOPREFIX);
    SetBkMode(hdc, old_bk);
    SetTextColor(hdc, old_c);
    if (old_f != NULL) {
        SelectObject(hdc, old_f);
    }
}

static void wnd_metin_ayarla(HWND hwnd, const char *utf8) {
    wchar_t wbuf[4096];
    gui_utf8_to_wide(utf8, wbuf, 4096);
    SetWindowTextW(hwnd, wbuf);
}

static void wnd_metin_al(HWND hwnd, char *ubuf, int ucap) {
    wchar_t wbuf[512];
    GetWindowTextW(hwnd, wbuf, 512);
    gui_wide_to_utf8(wbuf, ubuf, ucap);
    satir_sonu_temizle(ubuf);
    metin_bosluk_kirp(ubuf);
}

static void t3_trie_mod_senkronize(GuiDurum *st, int eski_mod, int yeni_mod) {
    if (st == NULL) {
        return;
    }
    if (eski_mod == 1) {
        wnd_metin_al(st->t3_onek_kutu, st->trie_alici_onek, sizeof(st->trie_alici_onek));
    } else if (eski_mod == 2) {
        wnd_metin_al(st->t3_onek_kutu, st->trie_sehir_onek, sizeof(st->trie_sehir_onek));
    }

    if (yeni_mod == 1) {
        wnd_metin_ayarla(st->t3_onek_lbl, "Alıcı Öneki:");
        wnd_metin_ayarla(st->t3_onek_kutu, st->trie_alici_onek);
        guvenli_strncpy(st->trie_vurgulanan_onek, st->trie_alici_onek, sizeof(st->trie_vurgulanan_onek));
    } else if (yeni_mod == 2) {
        wnd_metin_ayarla(st->t3_onek_lbl, "Şehir Öneki:");
        wnd_metin_ayarla(st->t3_onek_kutu, st->trie_sehir_onek);
        guvenli_strncpy(st->trie_vurgulanan_onek, st->trie_sehir_onek, sizeof(st->trie_vurgulanan_onek));
    } else {
        wnd_metin_ayarla(st->t3_onek_lbl, "Trie Öneki:");
    }
}

static int gui_ondalik_coz(const char *metin, double *sonuc) {
    char buf[64];
    char *son;
    double val;
    size_t i;

    if (metin == NULL || sonuc == NULL) {
        return 0;
    }
    guvenli_strncpy(buf, metin, sizeof(buf));
    metin_bosluk_kirp(buf);
    if (buf[0] == '\0') {
        return 0;
    }
    for (i = 0; buf[i] != '\0'; i++) {
        if (buf[i] == ',') {
            buf[i] = '.';
        }
    }
    errno = 0;
    val = strtod(buf, &son);
    while (*son != '\0' && isspace((unsigned char)*son)) {
        son++;
    }
    if (errno != 0 || *son != '\0' || !isfinite(val)) {
        return 0;
    }
    *sonuc = val;
    return 1;
}

static int gui_tamsayi_coz(const char *metin, int *sonuc) {
    char buf[64];
    char *son;
    long val;

    if (metin == NULL || sonuc == NULL) {
        return 0;
    }
    guvenli_strncpy(buf, metin, sizeof(buf));
    metin_bosluk_kirp(buf);
    if (buf[0] == '\0') {
        return 0;
    }
    errno = 0;
    val = strtol(buf, &son, 10);
    while (*son != '\0' && isspace((unsigned char)*son)) {
        son++;
    }
    if (errno != 0 || *son != '\0') {
        return 0;
    }
    *sonuc = (int)val;
    return 1;
}

static WNDPROC s_eski_edit_proc = NULL;

static LRESULT CALLBACK enter_edit_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN && wParam == VK_RETURN) {
        int id = GetDlgCtrlID(hwnd);
        int hedef_btn = 0;
        if (id == ID_T0_ARAMA_KUTU) hedef_btn = ID_T0_BTN_ARA;
        else if (id == ID_T3_ONEK_KUTU) hedef_btn = ID_T3_BTN_VURGULA;
        else if (id == ID_T5_TAKIP) hedef_btn = ID_T5_BTN_KARGO_RAPOR;
        if (hedef_btn != 0) {
            SendMessageW(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(hedef_btn, BN_CLICKED), (LPARAM)hwnd);
            return 0;
        }
    }
    if (msg == WM_CHAR && wParam == '\r') {
        return 0;
    }
    return CallWindowProcW(s_eski_edit_proc, hwnd, msg, wParam, lParam);
}

static void edit_enter_bagla(HWND edit_hwnd) {
    if (edit_hwnd != NULL) {
        WNDPROC prev = (WNDPROC)(UINT_PTR)SetWindowLongPtrW(
            edit_hwnd, GWLP_WNDPROC, (LONG_PTR)(UINT_PTR)enter_edit_proc);
        if (s_eski_edit_proc == NULL) {
            s_eski_edit_proc = prev;
        }
    }
}

static void durum_guncelle(GuiDurum *st, const char *mesaj) {
    guvenli_strncpy(st->son_durum_mesaji, mesaj, sizeof(st->son_durum_mesaji));
    wnd_metin_ayarla(st->alt_durum, st->son_durum_mesaji);
}

static HWND kontrol_olustur(HWND parent,
                            const wchar_t *sinif,
                            const char *metin_utf8,
                            DWORD stil,
                            DWORD ex_stil,
                            int id,
                            HFONT font) {
    wchar_t wbuf[256];
    HWND h;
    gui_utf8_to_wide(metin_utf8, wbuf, 256);
    h = CreateWindowExW(ex_stil, sinif, wbuf, stil | WS_CHILD,
                        0, 0, 100, 28, parent, (HMENU)(UINT_PTR)id,
                        GetModuleHandleW(NULL), NULL);
    if (h != NULL && font != NULL) {
        SendMessageW(h, WM_SETFONT, (WPARAM)font, TRUE);
    }
    return h;
}

static void cb_ekle_utf8(HWND cb, const char *utf8) {
    wchar_t wbuf[128];
    gui_utf8_to_wide(utf8, wbuf, 128);
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)wbuf);
}

static void lv_sutun_ekle(HWND lv, int col, const char *baslik_utf8, int genislik) {
    LVCOLUMNW lvc;
    wchar_t wbuf[64];
    ZeroMemory(&lvc, sizeof(lvc));
    gui_utf8_to_wide(baslik_utf8, wbuf, 64);
    lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    lvc.cx = genislik;
    lvc.pszText = wbuf;
    lvc.iSubItem = col;
    SendMessageW(lv, LVM_INSERTCOLUMNW, (WPARAM)col, (LPARAM)&lvc);
}

static void lv_alt_yaz(HWND lv, int satir, int sutun, const char *utf8) {
    LVITEMW lvi;
    wchar_t wbuf[128];
    ZeroMemory(&lvi, sizeof(lvi));
    gui_utf8_to_wide(utf8, wbuf, 128);
    lvi.iSubItem = sutun;
    lvi.pszText = wbuf;
    SendMessageW(lv, LVM_SETITEMTEXTW, (WPARAM)satir, (LPARAM)&lvi);
}

static int lv_satir_ekle(HWND lv, int satir, const char *ilk_sutun_utf8) {
    LVITEMW lvi;
    wchar_t wbuf[128];
    ZeroMemory(&lvi, sizeof(lvi));
    gui_utf8_to_wide(ilk_sutun_utf8, wbuf, 128);
    lvi.mask = LVIF_TEXT;
    lvi.iItem = satir;
    lvi.iSubItem = 0;
    lvi.pszText = wbuf;
    return (int)SendMessageW(lv, LVM_INSERTITEMW, 0, (LPARAM)&lvi);
}

/* --- Veri Doldurma ve Yenileme Fonksiyonlari --- */

static void kargo_satiri_lv_ekle(HWND lv, int idx, const Kargo *k) {
    char rota[112];
    char agirlik[24];
    char ucret[24];
    char sure[24];
    int row;

    snprintf(rota, sizeof(rota), "%s -> %s", k->kaynak_sehir, k->hedef_sehir);
    snprintf(agirlik, sizeof(agirlik), "%.1f kg", k->agirlik_kg);
    snprintf(ucret, sizeof(ucret), "%.2f TL", kargo_ucret_hesapla(k));
    snprintf(sure, sizeof(sure), "%d saat", kargo_teslim_suresi_hesapla(k));

    row = lv_satir_ekle(lv, idx, k->takip_no);
    lv_alt_yaz(lv, row, 1, gui_tip_adi(k));
    lv_alt_yaz(lv, row, 2, k->gonderici);
    lv_alt_yaz(lv, row, 3, k->alici);
    lv_alt_yaz(lv, row, 4, rota);
    lv_alt_yaz(lv, row, 5, agirlik);
    lv_alt_yaz(lv, row, 6, gui_oncelik_metin(k->oncelik));
    lv_alt_yaz(lv, row, 7, gui_durum_metin(k->durum));
    lv_alt_yaz(lv, row, 8, ucret);
    lv_alt_yaz(lv, row, 9, sure);
}

static int kargo_metin_eslesir_mi(const Kargo *k, const char *sorgu) {
    if (k == NULL || sorgu == NULL || sorgu[0] == '\0') {
        return 1;
    }
    return metin_icerir_turkce_duyarsiz(k->takip_no, sorgu) ||
           metin_icerir_turkce_duyarsiz(k->gonderici, sorgu) ||
           metin_icerir_turkce_duyarsiz(k->alici, sorgu) ||
           metin_icerir_turkce_duyarsiz(k->kaynak_sehir, sorgu) ||
           metin_icerir_turkce_duyarsiz(k->hedef_sehir, sorgu) ||
           metin_icerir_turkce_duyarsiz(gui_tip_adi(k), sorgu) ||
           metin_icerir_turkce_duyarsiz(gui_oncelik_metin(k->oncelik), sorgu) ||
           metin_icerir_turkce_duyarsiz(gui_durum_metin(k->durum), sorgu);
}

static void sehir_kombolarini_doldur(GuiDurum *st) {
    const SehirGrafi *g = st->sys->graf;
    HWND kombolar[5];
    int ci;

    kombolar[0] = st->t1_kaynak;
    kombolar[1] = st->t1_hedef;
    kombolar[2] = st->t2_dij_bas;
    kombolar[3] = st->t2_dij_var;
    kombolar[4] = st->t2_prim_bas;

    for (ci = 0; ci < 5; ci++) {
        char onceki[64];
        const SehirDugumu *s = g->sehir_basi;
        wnd_metin_al(kombolar[ci], onceki, sizeof(onceki));
        SendMessageW(kombolar[ci], CB_RESETCONTENT, 0, 0);
        while (s != NULL) {
            cb_ekle_utf8(kombolar[ci], s->ad);
            s = s->sonraki;
        }
        if (onceki[0] != '\0') {
            wchar_t wbuf[64];
            int idx;
            gui_utf8_to_wide(onceki, wbuf, 64);
            idx = (int)SendMessageW(kombolar[ci], CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)wbuf);
            if (idx != CB_ERR) {
                SendMessageW(kombolar[ci], CB_SETCURSEL, (WPARAM)idx, 0);
                continue;
            }
        }
        if (ci == 1) {
            int adet = (int)SendMessageW(kombolar[ci], CB_GETCOUNT, 0, 0);
            SendMessageW(kombolar[ci], CB_SETCURSEL, (WPARAM)(adet > 1 ? 1 : 0), 0);
        } else if (ci == 3) {
            int adet = (int)SendMessageW(kombolar[ci], CB_GETCOUNT, 0, 0);
            SendMessageW(kombolar[ci], CB_SETCURSEL, (WPARAM)(adet > 0 ? adet - 1 : 0), 0);
        } else {
            SendMessageW(kombolar[ci], CB_SETCURSEL, 0, 0);
        }
    }
}

static void t0_listeyi_guncelle(GuiDurum *st, int mod, const char *sorgu) {
    const KargoSistemi *sys = st->sys;
    char q[128];
    char bilgi[256];
    int sayac = 0;

    guvenli_strncpy(q, sorgu != NULL ? sorgu : "", sizeof(q));
    metin_bosluk_kirp(q);

    SendMessageW(st->t0_liste, WM_SETREDRAW, FALSE, 0);
    SendMessageW(st->t0_liste, LVM_DELETEALLITEMS, 0, 0);

    if (mod >= 0 && mod <= 4 && q[0] == '\0') {
        snprintf(bilgi, sizeof(bilgi),
                 "[BİLGİ] Seçilen arama modu için yukarıdaki kutuya bir sorgu girip 'Ara / Filtre' butonuna basın.");
    } else if (mod == 0) {
        Kargo *k = hash_ara(sys->hash_tablosu, q);
        if (k != NULL) {
            kargo_satiri_lv_ekle(st->t0_liste, 0, k);
            sayac = 1;
        }
        snprintf(bilgi, sizeof(bilgi),
                 "[HASH TABLOSU O(1)] '%s' aramasında %d kayıt bulundu.", q, sayac);
    } else if (mod == 1) {
        size_t n = 0;
        Kargo **dizi = bagli_liste_diziye_kopyala(sys->kargo_listesi, &n);
        SiralaMetrik ms, mi;
        long idx = -1;
        if (dizi != NULL && n > 0) {
            siralama_mergesort(dizi, n, SIRALA_TAKIP_NO_ARTAN, &ms);
            idx = siralama_ikili_arama_takip_no(dizi, n, q, &mi);
            if (idx >= 0) {
                kargo_satiri_lv_ekle(st->t0_liste, 0, dizi[idx]);
                sayac = 1;
            }
            snprintf(bilgi, sizeof(bilgi),
                     "[İKİLİ ARAMA O(log n)] '%s' %zu kayıtta %llu karşılaştırma (%.4f ms) -> %s (indis=%ld).",
                     q, n, mi.karsilastirma_sayisi, mi.sure_ms,
                     sayac ? "bulundu" : "bulunamadı", idx);
            free(dizi);
        } else {
            free(dizi);
            snprintf(bilgi, sizeof(bilgi), "[İKİLİ ARAMA] Liste boş.");
        }
    } else if (mod == 2 || mod == 3) {
        Kargo *sonuclar[250];
        const Trie *t = (mod == 2) ? sys->alici_trie : sys->sehir_trie;
        size_t toplam = trie_on_ek_ara(t, q, sonuclar, 250);
        size_t limit = toplam < 250 ? toplam : 250;
        size_t i;
        for (i = 0; i < limit; i++) {
            kargo_satiri_lv_ekle(st->t0_liste, (int)i, sonuclar[i]);
        }
        sayac = (int)limit;
        snprintf(bilgi, sizeof(bilgi),
                 "[TRIE O(L)] '%s' %s öneki için %zu eşleşme bulundu (gösterilen: %d).",
                 q, mod == 2 ? "alıcı" : "hedef şehir", toplam, sayac);
    } else if (mod == 4) {
        double min_kg = 0.0, max_kg = 10000.0;
        Kargo *sonuclar[250];
        char *tire = strchr(q, '-');
        char *bosluk = strchr(q, ' ');
        size_t toplam, limit, i;
        if (tire == NULL && bosluk != NULL && bosluk[1] != '\0') {
            double ag = 0.0;
            char ag_str[64];
            char tn[64];
            size_t ag_len = (size_t)(bosluk - q);
            if (ag_len >= sizeof(ag_str)) ag_len = sizeof(ag_str) - 1;
            memcpy(ag_str, q, ag_len);
            ag_str[ag_len] = '\0';
            guvenli_strncpy(tn, bosluk + 1, sizeof(tn));
            metin_bosluk_kirp(tn);
            if (!gui_ondalik_coz(ag_str, &ag) || ag < 0.0 || tn[0] == '\0') {
                snprintf(bilgi, sizeof(bilgi),
                         "[HATA] Geçersiz ağırlık/takip sorgusu. Örnek: '4.5 TRK10001' veya '5-15'.");
            } else {
                Kargo *tek = bst_ara(sys->agirlik_bst, ag, tn);
                if (tek != NULL) {
                    kargo_satiri_lv_ekle(st->t0_liste, 0, tek);
                    sayac = 1;
                }
                snprintf(bilgi, sizeof(bilgi),
                         "[AĞIRLIK BST ARA O(log n)] (%.1f kg, %s) -> %d eşleşme.",
                         ag, tn, sayac);
            }
        } else {
            int gecerli = 0;
            if (tire != NULL) {
                char sol_s[64], sag_s[64];
                size_t sol_len = (size_t)(tire - q);
                if (sol_len >= sizeof(sol_s)) sol_len = sizeof(sol_s) - 1;
                memcpy(sol_s, q, sol_len);
                sol_s[sol_len] = '\0';
                guvenli_strncpy(sag_s, tire + 1, sizeof(sag_s));
                if (gui_ondalik_coz(sol_s, &min_kg) && gui_ondalik_coz(sag_s, &max_kg) &&
                    min_kg >= 0.0 && max_kg >= 0.0) {
                    gecerli = 1;
                }
            } else if (gui_ondalik_coz(q, &min_kg) && min_kg >= 0.0) {
                max_kg = min_kg;
                gecerli = 1;
            }
            if (!gecerli) {
                snprintf(bilgi, sizeof(bilgi),
                         "[HATA] Geçersiz ağırlık aralığı. Örnek: '5-15', '12.5' veya '4.5 TRK10001'.");
            } else {
                if (max_kg < min_kg) { double tmp = min_kg; min_kg = max_kg; max_kg = tmp; }
                toplam = bst_aralik_sorgu(sys->agirlik_bst, min_kg, max_kg, sonuclar, 250);
                limit = toplam < 250 ? toplam : 250;
                for (i = 0; i < limit; i++) {
                    kargo_satiri_lv_ekle(st->t0_liste, (int)i, sonuclar[i]);
                }
                sayac = (int)limit;
                snprintf(bilgi, sizeof(bilgi),
                         "[AĞIRLIK BST] [%.1f - %.1f] kg aralığında %zu kayıt bulundu (gösterilen: %d).",
                         min_kg, max_kg, toplam, sayac);
            }
        }
    } else {
        const ListeDugum *cur = sys->kargo_listesi->bas;
        while (cur != NULL) {
            const Kargo *k = cur->veri;
            int uygun = 1;
            if (mod == 6 && k->durum != DURUM_BEKLEMEDE) uygun = 0;
            else if (mod == 7 && k->durum != DURUM_DAGITIMDA) uygun = 0;
            else if (mod == 8 && k->durum != DURUM_TESLIM_EDILDI) uygun = 0;
            if (uygun && q[0] != '\0' && !kargo_metin_eslesir_mi(k, q)) {
                uygun = 0;
            }
            if (uygun) {
                kargo_satiri_lv_ekle(st->t0_liste, sayac, k);
                sayac++;
            }
            cur = cur->sonraki;
        }
        if (q[0] != '\0') {
            snprintf(bilgi, sizeof(bilgi),
                     "Bağlı Liste deposunda '%s' filtresiyle %d kargo listelendi (Toplam sistem kaydı: %zu).",
                     q, sayac, sys->kargo_listesi->boyut);
        } else {
            snprintf(bilgi, sizeof(bilgi),
                     "Bağlı Liste deposundan %d kargo listelendi (Toplam sistem kaydı: %zu).",
                     sayac, sys->kargo_listesi->boyut);
        }
    }

    SendMessageW(st->t0_liste, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->t0_liste, NULL, TRUE);
    wnd_metin_ayarla(st->t0_bilgi, bilgi);
}

static void t1_heap_listeyi_guncelle(GuiDurum *st) {
    const OncelikKuyrugu *pq = st->sys->oncelik_kuyrugu;
    size_t limit = pq->boyut < 100 ? pq->boyut : 100;
    size_t i;

    SendMessageW(st->t1_heap_liste, WM_SETREDRAW, FALSE, 0);
    SendMessageW(st->t1_heap_liste, LVM_DELETEALLITEMS, 0, 0);

    for (i = 0; i < limit; i++) {
        const Kargo *k = pq->dizi[i];
        char indeks_buf[24];
        char rota[128];
        char ucret[24];
        int row;

        snprintf(indeks_buf, sizeof(indeks_buf), i == 0 ? "[0] KÖK" : "[%zu]", i);
        snprintf(rota, sizeof(rota), "%s -> %s", k->kaynak_sehir, k->hedef_sehir);
        snprintf(ucret, sizeof(ucret), "%.2f TL", kargo_ucret_hesapla(k));

        row = lv_satir_ekle(st->t1_heap_liste, (int)i, indeks_buf);
        lv_alt_yaz(st->t1_heap_liste, row, 1, k->takip_no);
        lv_alt_yaz(st->t1_heap_liste, row, 2, gui_oncelik_metin(k->oncelik));
        lv_alt_yaz(st->t1_heap_liste, row, 3, gui_tip_adi(k));
        lv_alt_yaz(st->t1_heap_liste, row, 4, rota);
        lv_alt_yaz(st->t1_heap_liste, row, 5, ucret);
    }

    SendMessageW(st->t1_heap_liste, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->t1_heap_liste, NULL, TRUE);
    InvalidateRect(st->t1_tepe_panel, NULL, FALSE);
}

static void perf_csv_yolu_coz(const GuiDurum *st, char *cikti, size_t boyut) {
    FILE *fp = fopen(VARSAYILAN_PERFORMANS_DOSYASI, "r");
    if (fp != NULL) {
        fclose(fp);
        guvenli_strncpy(cikti, VARSAYILAN_PERFORMANS_DOSYASI, boyut);
        return;
    }
    fp = fopen("../" VARSAYILAN_PERFORMANS_DOSYASI, "r");
    if (fp != NULL) {
        fclose(fp);
        guvenli_strncpy(cikti, "../" VARSAYILAN_PERFORMANS_DOSYASI, boyut);
        return;
    }
    if (strncmp(st->sys->kargo_dosyasi, "../", 3) == 0) {
        guvenli_strncpy(cikti, "../" VARSAYILAN_PERFORMANS_DOSYASI, boyut);
    } else {
        guvenli_strncpy(cikti, VARSAYILAN_PERFORMANS_DOSYASI, boyut);
    }
}

static void t4_perf_csv_yukle(GuiDurum *st) {
    char yol[256];
    FILE *fp;
    char satir[512];
    size_t i;

    perf_csv_yolu_coz(st, yol, sizeof(yol));
    fp = fopen(yol, "r");
    st->perf_satir_sayisi = 0;

    if (fp != NULL) {
        while (fgets(satir, sizeof(satir), fp) != NULL && st->perf_satir_sayisi < MAX_PERF_SATIR) {
            char *alan[7];
            char *p = satir;
            char ayirici = ',';
            int idx = 0;
            satir_sonu_temizle(satir);
            if (satir[0] == '\0' || strncmp(satir, "Olcek", 5) == 0) {
                continue;
            }
            if (strchr(satir, ',') == NULL && strchr(satir, ';') != NULL) {
                ayirici = ';';
            }
            alan[idx++] = p;
            while (*p != '\0' && idx < 7) {
                if (*p == ayirici) {
                    *p = '\0';
                    alan[idx++] = p + 1;
                }
                p++;
            }
            if (idx >= 4) {
                GuiPerfSatir *ps = &st->perf_satirlar[st->perf_satir_sayisi];
                ps->kayit_sayisi = (size_t)strtoul(alan[0], NULL, 10);
                guvenli_strncpy(ps->algoritma, alan[2], sizeof(ps->algoritma));
                ps->sure_ms = strtod(alan[3], NULL);
                ps->karsilastirma = (idx > 4 && alan[4][0] != '-') ? strtoull(alan[4], NULL, 10) : 0ULL;
                ps->tasima = (idx > 5 && alan[5][0] != '-') ? strtoull(alan[5], NULL, 10) : 0ULL;
                guvenli_strncpy(ps->notlar, idx > 6 ? alan[6] : "", sizeof(ps->notlar));
                st->perf_satir_sayisi++;
            }
        }
        fclose(fp);
    }

    SendMessageW(st->t4_perf_liste, WM_SETREDRAW, FALSE, 0);
    SendMessageW(st->t4_perf_liste, LVM_DELETEALLITEMS, 0, 0);
    for (i = 0; i < st->perf_satir_sayisi; i++) {
        const GuiPerfSatir *ps = &st->perf_satirlar[i];
        char n_buf[24], s_buf[24], k_buf[32], t_buf[32];
        int row;
        snprintf(n_buf, sizeof(n_buf), "%zu", ps->kayit_sayisi);
        snprintf(s_buf, sizeof(s_buf), ps->sure_ms < 0.0 ? "Atlandı" : "%.3f ms", ps->sure_ms);
        snprintf(k_buf, sizeof(k_buf), ps->karsilastirma > 0 ? "%llu" : "-", ps->karsilastirma);
        snprintf(t_buf, sizeof(t_buf), ps->tasima > 0 ? "%llu" : "-", ps->tasima);

        row = lv_satir_ekle(st->t4_perf_liste, (int)i, n_buf);
        lv_alt_yaz(st->t4_perf_liste, row, 1, ps->algoritma);
        lv_alt_yaz(st->t4_perf_liste, row, 2, s_buf);
        lv_alt_yaz(st->t4_perf_liste, row, 3, k_buf);
        lv_alt_yaz(st->t4_perf_liste, row, 4, t_buf);
        lv_alt_yaz(st->t4_perf_liste, row, 5, ps->notlar);
    }
    SendMessageW(st->t4_perf_liste, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->t4_grafik_canvas, NULL, FALSE);
}

static void tum_verileri_tazele(GuiDurum *st) {
    int mod = (int)SendMessageW(st->t0_arama_mod, CB_GETCURSEL, 0, 0);
    char sorgu[64];
    if (mod < 0) mod = 5;
    wnd_metin_al(st->t0_arama_kutu, sorgu, sizeof(sorgu));

    sehir_kombolarini_doldur(st);
    t0_listeyi_guncelle(st, mod, sorgu);
    t1_heap_listeyi_guncelle(st);

    InvalidateRect(st->t0_kpi_panel, NULL, FALSE);
    InvalidateRect(st->t2_map_canvas, NULL, FALSE);
    InvalidateRect(st->t3_canvas, NULL, FALSE);
    InvalidateRect(st->t5_sistem_panel, NULL, FALSE);
}

/* --- İş Mantığı ve Buton Olayları --- */

static void aktif_harita_sonuclarini_temizle(GuiDurum *st) {
    if (st->aktif_rota_var) {
        graf_rota_sonucu_temizle(&st->aktif_rota);
        st->aktif_rota_var = 0;
    }
    if (st->aktif_mst_var) {
        graf_mst_sonucu_temizle(&st->aktif_mst);
        st->aktif_mst_var = 0;
    }
    if (st->aktif_dolasim_var) {
        graf_dolasim_temizle(&st->aktif_dolasim);
        st->aktif_dolasim_var = 0;
    }
}

static void kombo_metin_sec(HWND cb, const char *metin) {
    wchar_t wbuf[64];
    int idx;
    if (cb == NULL || metin == NULL || metin[0] == '\0') {
        return;
    }
    gui_utf8_to_wide(metin, wbuf, 64);
    idx = (int)SendMessageW(cb, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)wbuf);
    if (idx != CB_ERR) {
        SendMessageW(cb, CB_SETCURSEL, (WPARAM)idx, 0);
    }
}

static void t1_tip_etiketleri_guncelle(GuiDurum *st) {
    int secim = (int)SendMessageW(st->t1_tip, CB_GETCURSEL, 0, 0);
    if (secim == 0) {
        wnd_metin_ayarla(st->t1_ek1_lbl, "Sigortalı mı (1/0):");
        wnd_metin_ayarla(st->t1_ek1, "1");
        wnd_metin_ayarla(st->t1_ek2_lbl, "Ek Alan (Yok):");
        wnd_metin_ayarla(st->t1_ek2, "-");
        EnableWindow(st->t1_ek2, FALSE);
    } else if (secim == 1) {
        wnd_metin_ayarla(st->t1_ek1_lbl, "Hız Katsayısı (1.2-3.0):");
        wnd_metin_ayarla(st->t1_ek1, "2.0");
        wnd_metin_ayarla(st->t1_ek2_lbl, "Garanti (Saat 4-72):");
        wnd_metin_ayarla(st->t1_ek2, "12");
        EnableWindow(st->t1_ek2, TRUE);
    } else {
        wnd_metin_ayarla(st->t1_ek1_lbl, "Hassasiyet (1.0-5.0):");
        wnd_metin_ayarla(st->t1_ek1, "4.0");
        wnd_metin_ayarla(st->t1_ek2_lbl, "Özel Kasa (1/0):");
        wnd_metin_ayarla(st->t1_ek2, "1");
        EnableWindow(st->t1_ek2, TRUE);
    }
}

static void aksiyon_kargo_ekle(GuiDurum *st) {
    char takip[24], gond[64], alici[64], kaynak[48], hedef[48];
    char agirlik_s[32], ek1_s[32], ek2_s[32];
    double agirlik = 0.0, mesafe = 350.0;
    int tip, onc;
    Kargo *yeni = NULL;
    const SehirDugumu *ks;
    const SehirDugumu *hs;
    char rota_bilgi[256] = "";
    char sonuc[640];

    wnd_metin_al(st->t1_takip, takip, sizeof(takip));
    wnd_metin_al(st->t1_gond, gond, sizeof(gond));
    wnd_metin_al(st->t1_alici, alici, sizeof(alici));
    wnd_metin_al(st->t1_kaynak, kaynak, sizeof(kaynak));
    wnd_metin_al(st->t1_hedef, hedef, sizeof(hedef));
    wnd_metin_al(st->t1_agirlik, agirlik_s, sizeof(agirlik_s));
    wnd_metin_al(st->t1_ek1, ek1_s, sizeof(ek1_s));
    wnd_metin_al(st->t1_ek2, ek2_s, sizeof(ek2_s));

    metin_virgul_temizle(gond);
    metin_virgul_temizle(alici);
    metin_virgul_temizle(kaynak);
    metin_virgul_temizle(hedef);

    if (gond[0] == '\0' || alici[0] == '\0' || kaynak[0] == '\0' || hedef[0] == '\0') {
        wnd_metin_ayarla(st->t1_ekle_cikti, "[HATA] Gönderici, alıcı ve şehir alanları boş bırakılamaz.");
        return;
    }

    if (metin_esit_turkce_duyarsiz(kaynak, hedef)) {
        wnd_metin_ayarla(st->t1_ekle_cikti, "[HATA] Kaynak ve hedef şehir aynı olamaz.");
        return;
    }

    ks = graf_sehir_ara(st->sys->graf, kaynak);
    if (ks != NULL) {
        guvenli_strncpy(kaynak, ks->ad, sizeof(kaynak));
    }
    hs = graf_sehir_ara(st->sys->graf, hedef);
    if (hs != NULL) {
        guvenli_strncpy(hedef, hs->ad, sizeof(hedef));
    }

    if (takip[0] == '\0' || metin_esit_duyarsiz(takip, "OTO")) {
        sistem_otomatik_takip_no_uret(st->sys, takip, sizeof(takip));
    } else {
        if (strchr(takip, ',') != NULL || strchr(takip, ' ') != NULL) {
            wnd_metin_ayarla(st->t1_ekle_cikti, "[HATA] Takip numarası boşluk veya virgül içeremez.");
            return;
        }
        if (hash_ara(st->sys->hash_tablosu, takip) != NULL) {
            snprintf(sonuc, sizeof(sonuc), "[HATA] '%s' takip numaralı kargo zaten mevcut!", takip);
            wnd_metin_ayarla(st->t1_ekle_cikti, sonuc);
            return;
        }
    }

    if (!gui_ondalik_coz(agirlik_s, &agirlik) || agirlik < 0.1 || agirlik > 10000.0) {
        wnd_metin_ayarla(st->t1_ekle_cikti, "[HATA] Ağırlık 0.1 ile 10000.0 kg arasında geçerli bir sayı olmalıdır.");
        return;
    }

    tip = (int)SendMessageW(st->t1_tip, CB_GETCURSEL, 0, 0);
    onc = (int)SendMessageW(st->t1_oncelik, CB_GETCURSEL, 0, 0) + 1;
    if (onc < 1 || onc > 3) onc = 3;

    if (tip == 0) {
        int sig = 0;
        if (!gui_tamsayi_coz(ek1_s, &sig) || (sig != 0 && sig != 1)) {
            wnd_metin_ayarla(st->t1_ekle_cikti, "[HATA] Sigorta alanı 0 (Hayır) veya 1 (Evet) olmalıdır.");
            return;
        }
        yeni = NULL;
    } else if (tip == 1) {
        double hiz = 0.0;
        int gar = 0;
        if (!gui_ondalik_coz(ek1_s, &hiz) || hiz < 1.2 || hiz > 3.0) {
            wnd_metin_ayarla(st->t1_ekle_cikti, "[HATA] Hız katsayısı 1.2 ile 3.0 arasında olmalıdır.");
            return;
        }
        if (!gui_tamsayi_coz(ek2_s, &gar) || gar < 4 || gar > 72) {
            wnd_metin_ayarla(st->t1_ekle_cikti, "[HATA] Garanti süresi 4 ile 72 saat arasında tam sayı olmalıdır.");
            return;
        }
    } else {
        double has = 0.0;
        int kasa = 0;
        if (!gui_ondalik_coz(ek1_s, &has) || has < 1.0 || has > 5.0) {
            wnd_metin_ayarla(st->t1_ekle_cikti, "[HATA] Hassasiyet derecesi 1.0 ile 5.0 arasında olmalıdır.");
            return;
        }
        if (!gui_tamsayi_coz(ek2_s, &kasa) || (kasa != 0 && kasa != 1)) {
            wnd_metin_ayarla(st->t1_ekle_cikti, "[HATA] Özel kasa alanı 0 (Hayır) veya 1 (Evet) olmalıdır.");
            return;
        }
    }

    {
        RotaSonucu rs;
        if (graf_dijkstra_en_kisa_yol(st->sys->graf, kaynak, hedef, &rs) && rs.bulundu) {
            mesafe = rs.toplam_mesafe_km;
            if (rs.adim_sayisi == 2) {
                snprintf(rota_bilgi, sizeof(rota_bilgi), "Doğrudan Graf Kenarı: %.1f km", mesafe);
            } else {
                snprintf(rota_bilgi, sizeof(rota_bilgi), "Dijkstra Çok Duraklı Yol (%zu durak): %.1f km",
                         rs.adim_sayisi, mesafe);
            }
            graf_rota_sonucu_temizle(&rs);
        } else {
            graf_rota_sonucu_temizle(&rs);
            snprintf(rota_bilgi, sizeof(rota_bilgi), "Graf bağlantısı dışı varsayılan: %.1f km", mesafe);
        }
    }

    if (tip == 0) {
        int sig = 0;
        gui_tamsayi_coz(ek1_s, &sig);
        yeni = standart_kargo_olustur(takip, gond, alici, kaynak, hedef, agirlik, mesafe,
                                      (OncelikSeviyesi)onc, DURUM_BEKLEMEDE,
                                      st->sys->sonraki_kayit_sirasi++, sig);
    } else if (tip == 1) {
        double hiz = 2.0;
        int gar = 12;
        gui_ondalik_coz(ek1_s, &hiz);
        gui_tamsayi_coz(ek2_s, &gar);
        yeni = ekspres_kargo_olustur(takip, gond, alici, kaynak, hedef, agirlik, mesafe,
                                     (OncelikSeviyesi)onc, DURUM_BEKLEMEDE,
                                     st->sys->sonraki_kayit_sirasi++, hiz, gar);
    } else {
        double has = 4.0;
        int kasa = 1;
        gui_ondalik_coz(ek1_s, &has);
        gui_tamsayi_coz(ek2_s, &kasa);
        yeni = kirilabilir_kargo_olustur(takip, gond, alici, kaynak, hedef, agirlik, mesafe,
                                         (OncelikSeviyesi)onc, DURUM_BEKLEMEDE,
                                         st->sys->sonraki_kayit_sirasi++, has, kasa);
    }

    {
        int konum = (int)SendMessageW(st->t1_konum, CB_GETCURSEL, 0, 0);
        size_t ekle_indeks = st->sys->kargo_listesi->boyut / 2;
        EklemeKonumu k_tur = (konum == 1) ? EKLE_BASA : ((konum == 2) ? EKLE_ARAYA : EKLE_SONA);
        if (yeni == NULL || !sistem_kargo_ekle(st->sys, yeni, k_tur, ekle_indeks)) {
            kargo_yok_et(yeni);
            wnd_metin_ayarla(st->t1_ekle_cikti, "[HATA] Bellek ayrılamadı veya takip no çakıştı.");
            return;
        }
    }

    snprintf(sonuc, sizeof(sonuc),
             "[BAŞARILI] %s (%s) tüm yapılara (Liste, Hash, Heap, 2x Trie, BST) eklendi!\r\n"
             "Rota: %s -> %s (%s)\r\n"
             "Polimorfik Ücret: %.2f TL  |  Tahmini Süre: %d saat  |  Geri Al (Stack) hazır",
             yeni->takip_no, gui_tip_adi(yeni),
             yeni->kaynak_sehir, yeni->hedef_sehir, rota_bilgi,
             kargo_ucret_hesapla(yeni), kargo_teslim_suresi_hesapla(yeni));
    wnd_metin_ayarla(st->t1_ekle_cikti, sonuc);
    wnd_metin_ayarla(st->t1_takip, "OTO");

    tum_verileri_tazele(st);
    durum_guncelle(st, "Yeni kargo Liste, Hash, Min-Heap, Trie x2, BST yapılarına ve Yığıta eklendi.");
}

static void aksiyon_en_oncelikli_cikar(GuiDurum *st) {
    Kargo *k = sistem_dagitima_cikar(st->sys);
    char log_buf[640];
    char dijkstra_yol[256] = "Doğrudan veya ağ dışı teslimat";

    if (k == NULL) {
        wnd_metin_ayarla(st->t1_dagitim_log, "[BİLGİ] Min-Heap kuyruğunda bekleyen kargo kalmadı.");
        return;
    }

    {
        RotaSonucu rs;
        if (graf_dijkstra_en_kisa_yol(st->sys->graf, k->kaynak_sehir, k->hedef_sehir, &rs)) {
            size_t pos = 0, i;
            pos += (size_t)snprintf(dijkstra_yol + pos, sizeof(dijkstra_yol) - pos,
                                    "%.1f km (", rs.toplam_mesafe_km);
            for (i = 0; i < rs.adim_sayisi && pos + 20 < sizeof(dijkstra_yol); i++) {
                pos += (size_t)snprintf(dijkstra_yol + pos, sizeof(dijkstra_yol) - pos,
                                        "%s%s", rs.yol_sehirleri[i]->ad,
                                        (i + 1 < rs.adim_sayisi) ? " -> " : ")");
            }
            graf_rota_sonucu_temizle(&rs);
        }
    }

    snprintf(log_buf, sizeof(log_buf),
             "[DAĞITIMA ÇIKARILDI -> FIFO KUYRUĞA EKLENDİ (%zu)]\r\n"
             "Takip No : %s  (%s | %s)\r\n"
             "Gönderici: %s -> Alıcı: %s\r\n"
             "Ücret    : %.2f TL | Tahmini Süre: %d saat\r\n"
             "Dijkstra : %s",
             st->sys->teslimat_kuyrugu->boyut,
             k->takip_no, gui_tip_adi(k), gui_oncelik_metin(k->oncelik),
             k->gonderici, k->alici,
             kargo_ucret_hesapla(k), kargo_teslim_suresi_hesapla(k), dijkstra_yol);
    wnd_metin_ayarla(st->t1_dagitim_log, log_buf);

    tum_verileri_tazele(st);
    durum_guncelle(st, "Min-Heap'ten çıkarıldı ve Teslimat Kuyruğuna (FIFO) alındı.");
}

static void aksiyon_teslim_et(GuiDurum *st) {
    Kargo *k = sistem_teslim_et(st->sys);
    char log_buf[512];
    if (k == NULL) {
        wnd_metin_ayarla(st->t1_dagitim_log, "[BİLGİ] Teslimat kuyruğunda (dağıtımda) bekleyen kargo yok.");
        durum_guncelle(st, "[BİLGİ] Teslimat kuyruğu boş.");
        return;
    }
    snprintf(log_buf, sizeof(log_buf),
             "[TESLİM EDİLDİ - FIFO KUYRUK DEQUEUE | Kalan: %zu]\r\n"
             "Takip No : %s (%s)\r\n"
             "Rota     : %s -> %s | Alıcı: %s\r\n"
             "Durum    : Teslim Edildi",
             st->sys->teslimat_kuyrugu->boyut,
             k->takip_no, gui_tip_adi(k),
             k->kaynak_sehir, k->hedef_sehir, k->alici);
    wnd_metin_ayarla(st->t1_dagitim_log, log_buf);
    tum_verileri_tazele(st);
    durum_guncelle(st, "Teslimat Kuyruğu (FIFO) önündeki kargo teslim edildi.");
}

static void aksiyon_geri_al(GuiDurum *st) {
    char msg[320];
    int ok = sistem_geri_al(st->sys, msg, sizeof(msg));
    wnd_metin_ayarla(st->t1_dagitim_log, msg);
    if (ok) {
        tum_verileri_tazele(st);
    }
    if (st->aktif_sekme == 0) {
        wnd_metin_ayarla(st->t0_bilgi, msg);
    }
    durum_guncelle(st, msg);
}

static void aksiyon_kargo_sil(GuiDurum *st) {
    int sec = (int)SendMessageW(st->t0_liste, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
    wchar_t wtakip[32];
    char takip[32];
    char msg[256];

    if (sec < 0) {
        durum_guncelle(st, "[UYARI] Lütfen listeden silmek istediğiniz kargoyu seçin.");
        return;
    }

    {
        LVITEMW lvi;
        ZeroMemory(&lvi, sizeof(lvi));
        lvi.iSubItem = 0;
        lvi.pszText = wtakip;
        lvi.cchTextMax = 32;
        SendMessageW(st->t0_liste, LVM_GETITEMTEXTW, (WPARAM)sec, (LPARAM)&lvi);
        gui_wide_to_utf8(wtakip, takip, sizeof(takip));
    }

    if (!sistem_kargo_sil(st->sys, takip)) {
        return;
    }

    tum_verileri_tazele(st);
    snprintf(msg, sizeof(msg), "[SİLİNDİ] '%s' tüm yapılardan kaldırıldı (Geri Al yığıtına itildi).", takip);
    wnd_metin_ayarla(st->t0_bilgi, msg);
    durum_guncelle(st, msg);
}

static void gui_sekme_degistir(GuiDurum *st, int yeni_sekme);

static void aksiyon_dijkstra_calistir(GuiDurum *st, const char *bas_override, const char *var_override) {
    char bas[48], varis[48];
    char sonuc[640];

    if (bas_override != NULL && var_override != NULL) {
        guvenli_strncpy(bas, bas_override, sizeof(bas));
        guvenli_strncpy(varis, var_override, sizeof(varis));
        kombo_metin_sec(st->t2_dij_bas, bas);
        kombo_metin_sec(st->t2_dij_var, varis);
    } else {
        wnd_metin_al(st->t2_dij_bas, bas, sizeof(bas));
        wnd_metin_al(st->t2_dij_var, varis, sizeof(varis));
    }

    aktif_harita_sonuclarini_temizle(st);

    if (graf_dijkstra_en_kisa_yol(st->sys->graf, bas, varis, &st->aktif_rota) && st->aktif_rota.bulundu) {
        size_t pos = 0, i;
        st->aktif_rota_var = 1;
        pos += (size_t)snprintf(sonuc + pos, sizeof(sonuc) - pos,
                                "=== DIJKSTRA EN KISA ROTA ===\r\n"
                                "Başlangıç -> Varış : %s -> %s\r\n"
                                "Toplam Mesafe      : %.1f km (%zu durak)\r\nRota : ",
                                st->aktif_rota.yol_sehirleri[0]->ad,
                                st->aktif_rota.yol_sehirleri[st->aktif_rota.adim_sayisi - 1]->ad,
                                st->aktif_rota.toplam_mesafe_km, st->aktif_rota.adim_sayisi);
        for (i = 0; i < st->aktif_rota.adim_sayisi && pos + 32 < sizeof(sonuc); i++) {
            pos += (size_t)snprintf(sonuc + pos, sizeof(sonuc) - pos, "%s%s",
                                    st->aktif_rota.yol_sehirleri[i]->ad,
                                    (i + 1 < st->aktif_rota.adim_sayisi) ? " ==> " : "");
        }
        wnd_metin_ayarla(st->t2_sonuc_cikti, sonuc);
        durum_guncelle(st, "Dijkstra en kısa yol hesaplandı ve haritada vurgulandı.");
    } else {
        graf_rota_sonucu_temizle(&st->aktif_rota);
        snprintf(sonuc, sizeof(sonuc), "[BİLGİ] %s ile %s arasında bağlı rota bulunamadı.", bas, varis);
        wnd_metin_ayarla(st->t2_sonuc_cikti, sonuc);
        durum_guncelle(st, sonuc);
    }

    InvalidateRect(st->t2_map_canvas, NULL, FALSE);
}

static void aksiyon_mst_calistir(GuiDurum *st, int prim_mi) {
    char bas[48];
    char sonuc[1024];
    int ok;

    aktif_harita_sonuclarini_temizle(st);

    if (prim_mi) {
        wnd_metin_al(st->t2_prim_bas, bas, sizeof(bas));
        ok = graf_mst_prim(st->sys->graf, bas, &st->aktif_mst);
        guvenli_strncpy(st->aktif_mst_algo, "Prim", sizeof(st->aktif_mst_algo));
    } else {
        ok = graf_mst_kruskal(st->sys->graf, &st->aktif_mst);
        guvenli_strncpy(st->aktif_mst_algo, "Kruskal", sizeof(st->aktif_mst_algo));
    }

    if (ok) {
        size_t pos = 0, i;
        st->aktif_mst_var = 1;
        pos += (size_t)snprintf(sonuc + pos, sizeof(sonuc) - pos,
                                "=== %s MST OMURGA (%zu Kenar | %.1f km | %s) ===\r\n",
                                st->aktif_mst_algo, st->aktif_mst.kenar_sayisi,
                                st->aktif_mst.toplam_mesafe_km,
                                st->aktif_mst.tum_ag_bagli_mi ? "Bağlı" : "Ayrık Bileşenler");
        for (i = 0; i < st->aktif_mst.kenar_sayisi && pos + 64 < sizeof(sonuc); i++) {
            pos += (size_t)snprintf(sonuc + pos, sizeof(sonuc) - pos,
                                    " %2zu. %s <-> %s (%.1f km)\r\n",
                                    i + 1, st->aktif_mst.kenarlar[i].kaynak,
                                    st->aktif_mst.kenarlar[i].hedef,
                                    st->aktif_mst.kenarlar[i].mesafe_km);
        }
        wnd_metin_ayarla(st->t2_sonuc_cikti, sonuc);
        durum_guncelle(st, "Minimum Kapsayan Ağaç (MST) hesaplandı ve haritada yeşil renkle çizildi.");
    } else {
        graf_mst_sonucu_temizle(&st->aktif_mst);
        wnd_metin_ayarla(st->t2_sonuc_cikti, "[HATA] MST hesaplanamadı (geçersiz başlangıç veya boş ağ).");
    }

    InvalidateRect(st->t2_map_canvas, NULL, FALSE);
}

static void aksiyon_dolasim_calistir(GuiDurum *st, int dfs_mi) {
    char bas[48];
    char sonuc[1024];
    int ok;

    wnd_metin_al(st->t2_prim_bas, bas, sizeof(bas));
    if (bas[0] == '\0') {
        wnd_metin_al(st->t2_dij_bas, bas, sizeof(bas));
    }

    aktif_harita_sonuclarini_temizle(st);

    ok = dfs_mi ? graf_dfs(st->sys->graf, bas, &st->aktif_dolasim)
                : graf_bfs(st->sys->graf, bas, &st->aktif_dolasim);
    guvenli_strncpy(st->aktif_dolasim_algo, dfs_mi ? "DFS" : "BFS", sizeof(st->aktif_dolasim_algo));

    if (ok && st->aktif_dolasim.sayi > 0) {
        size_t pos = 0, i;
        st->aktif_dolasim_var = 1;
        pos += (size_t)snprintf(sonuc + pos, sizeof(sonuc) - pos,
                                "=== %s GRAF DOLAŞMA (%s, %zu Şehir) ===\r\n",
                                st->aktif_dolasim_algo, st->aktif_dolasim.sehirler[0]->ad,
                                st->aktif_dolasim.sayi);
        for (i = 0; i < st->aktif_dolasim.sayi && pos + 64 < sizeof(sonuc); i++) {
            pos += (size_t)snprintf(sonuc + pos, sizeof(sonuc) - pos,
                                    "  #%2zu %-14s (%s: %d)\r\n",
                                    i + 1, st->aktif_dolasim.sehirler[i]->ad,
                                    dfs_mi ? "Derinlik" : "Aktarma",
                                    st->aktif_dolasim.seviye[i]);
        }
        wnd_metin_ayarla(st->t2_sonuc_cikti, sonuc);
        durum_guncelle(st, "Graf dolaşma tamamlandı ve ziyaret sırası haritada numaralandı.");
    } else {
        graf_dolasim_temizle(&st->aktif_dolasim);
        wnd_metin_ayarla(st->t2_sonuc_cikti, "[BİLGİ] Başlangıç şehri bulunamadı.");
    }

    InvalidateRect(st->t2_map_canvas, NULL, FALSE);
}

static void aksiyon_graf_duzenle(GuiDurum *st, int islem) {
    char s1[48], s2[48], mes_s[32];
    char msg[256];
    double mes = 0.0;

    wnd_metin_al(st->t2_sehir1, s1, sizeof(s1));
    wnd_metin_al(st->t2_sehir2, s2, sizeof(s2));
    wnd_metin_al(st->t2_mesafe, mes_s, sizeof(mes_s));
    metin_virgul_temizle(s1);
    metin_virgul_temizle(s2);

    if (islem == 0) {
        if (s1[0] == '\0') {
            wnd_metin_ayarla(st->t2_sonuc_cikti, "[HATA] Eklenecek şehir adını (Şehir 1) girin.");
            return;
        }
        if (graf_sehir_ara(st->sys->graf, s1) != NULL) {
            snprintf(msg, sizeof(msg), "[BİLGİ] '%s' şehri ağda zaten mevcut.", s1);
            wnd_metin_ayarla(st->t2_sonuc_cikti, msg);
            durum_guncelle(st, msg);
            return;
        }
        if (graf_sehir_ekle(st->sys->graf, s1) != NULL) {
            aktif_harita_sonuclarini_temizle(st);
            snprintf(msg, sizeof(msg), "[GRAF] '%s' şehri eklendi.", s1);
        } else {
            snprintf(msg, sizeof(msg), "[HATA] Şehir eklenemedi.");
        }
    } else if (islem == 1) {
        int mevcut_rota;
        if (s1[0] == '\0' || s2[0] == '\0' ||
            !gui_ondalik_coz(mes_s, &mes) || mes <= 0.0 || mes > 20000.0) {
            wnd_metin_ayarla(st->t2_sonuc_cikti, "[HATA] Geçerli iki şehir ve pozitif mesafe (1-20000 km) girin.");
            return;
        }
        if (metin_esit_turkce_duyarsiz(s1, s2)) {
            wnd_metin_ayarla(st->t2_sonuc_cikti, "[HATA] Başlangıç ve varış şehri aynı olamaz.");
            return;
        }
        mevcut_rota = (graf_rota_ara(st->sys->graf, s1, s2) != NULL);
        if (graf_rota_ekle(st->sys->graf, s1, s2, mes, 1)) {
            aktif_harita_sonuclarini_temizle(st);
            snprintf(msg, sizeof(msg), "[GRAF] '%s <-> %s' (%.1f km) çift yönlü rotası %s.",
                     s1, s2, mes, mevcut_rota ? "güncellendi" : "eklendi");
        } else {
            snprintf(msg, sizeof(msg), "[HATA] Rota eklenemedi (geçersiz veri).");
        }
    } else {
        if (s1[0] == '\0' || s2[0] == '\0') {
            wnd_metin_ayarla(st->t2_sonuc_cikti, "[HATA] Silinecek rota için Şehir 1 ve Şehir 2 alanlarını doldurun.");
            return;
        }
        if (graf_rota_sil(st->sys->graf, s1, s2, 1)) {
            aktif_harita_sonuclarini_temizle(st);
            snprintf(msg, sizeof(msg), "[GRAF] '%s <-> %s' rotası silindi.", s1, s2);
        } else {
            snprintf(msg, sizeof(msg), "[BİLGİ] '%s <-> %s' rotası bulunamadı.", s1, s2);
        }
    }

    wnd_metin_ayarla(st->t2_sonuc_cikti, msg);
    tum_verileri_tazele(st);
    durum_guncelle(st, msg);
}

static void aksiyon_liste_sirala(GuiDurum *st) {
    size_t n = 0, i;
    Kargo **dizi = bagli_liste_diziye_kopyala(st->sys->kargo_listesi, &n);
    int algo = (int)SendMessageW(st->t4_algo, CB_GETCURSEL, 0, 0);
    int kriter_idx = (int)SendMessageW(st->t4_kriter, CB_GETCURSEL, 0, 0);
    SiralaKriter kriter = (SiralaKriter)(kriter_idx + 1);
    SiralaMetrik metrik;
    const char *algo_ad = "QuickSort";
    char cikti[768];
    size_t pos = 0;

    if (dizi == NULL || n == 0) {
        free(dizi);
        wnd_metin_ayarla(st->t4_sirala_sonuc, "[BİLGİ] Sıralanacak kargo yok.");
        return;
    }

    if (algo == 0) { siralama_insertion_sort(dizi, n, kriter, &metrik); algo_ad = "InsertionSort O(n^2)"; }
    else if (algo == 1) { siralama_quicksort(dizi, n, kriter, &metrik); algo_ad = "QuickSort O(n log n)"; }
    else if (algo == 2) { siralama_mergesort(dizi, n, kriter, &metrik); algo_ad = "MergeSort O(n log n)"; }
    else { siralama_heapsort(dizi, n, kriter, &metrik); algo_ad = "HeapSort O(n log n)"; }

    pos += (size_t)snprintf(cikti + pos, sizeof(cikti) - pos,
                            "[%s | %zu Kayıt] Süre: %.4f ms | Karşılaştırma: %llu | Taşıma: %llu\r\n"
                            "İlk 4 Sonuç: ",
                            algo_ad, n, metrik.sure_ms,
                            metrik.karsilastirma_sayisi, metrik.tasima_sayisi);
    for (i = 0; i < (n < 4 ? n : 4) && pos + 64 < sizeof(cikti); i++) {
        if (kriter == SIRALA_ONCELIK_ARTAN) {
            pos += (size_t)snprintf(cikti + pos, sizeof(cikti) - pos,
                                    "%s(%s | %.1f TL)%s",
                                    dizi[i]->takip_no, gui_oncelik_metin(dizi[i]->oncelik),
                                    kargo_ucret_hesapla(dizi[i]),
                                    (i + 1 < (n < 4 ? n : 4)) ? ", " : "");
        } else {
            pos += (size_t)snprintf(cikti + pos, sizeof(cikti) - pos,
                                    "%s(%.1f TL | %.1f kg)%s",
                                    dizi[i]->takip_no, kargo_ucret_hesapla(dizi[i]),
                                    dizi[i]->agirlik_kg,
                                    (i + 1 < (n < 4 ? n : 4)) ? ", " : "");
        }
    }

    wnd_metin_ayarla(st->t4_sirala_sonuc, cikti);
    free(dizi);
    durum_guncelle(st, "Mevcut kargo dizisi seçilen algoritma ile başarıyla sıralandı.");
}

static void aksiyon_irapor_yaz(GuiDurum *st, int graf_mi) {
    char buf[2048];
    if (graf_mi) {
        const IRaporlanabilir *ar = graf_rapor_arayuzu(st->sys->graf);
        char csv[512];
        arayuz_csv_olustur(ar, csv, sizeof(csv));
        snprintf(buf, sizeof(buf),
                 "=== IRaporlanabilir ARAYÜZÜ: Dağıtım Ağı Grafı ===\r\n"
                 "Şehir Sayısı (V): %zu\r\n"
                 "Yönlü Kenar (2E): %zu\r\n"
                 "Arayüz CSV Satırı:\r\n%s",
                 st->sys->graf->sehir_sayisi,
                 st->sys->graf->kenar_sayisi, csv);
        (void)arayuz_tur_adi(ar);
    } else {
        char takip[32];
        Kargo *k;
        wnd_metin_al(st->t5_takip, takip, sizeof(takip));
        k = hash_ara(st->sys->hash_tablosu, takip);
        if (k == NULL) {
            snprintf(buf, sizeof(buf), "[BİLGİ] '%s' takip numaralı kargo bulunamadı.", takip);
        } else {
            const IRaporlanabilir *ar = kargo_rapor_arayuzu(k);
            char csv[512];
            arayuz_csv_olustur(ar, csv, sizeof(csv));
            snprintf(buf, sizeof(buf),
                     "=== IRaporlanabilir ARAYÜZÜ: %s ===\r\n"
                     "Takip No  : %s (%s)\r\n"
                     "Gönderici : %s  ->  Alıcı: %s\r\n"
                     "Rota      : %s -> %s (%.1f km)\r\n"
                     "Ağırlık   : %.2f kg | Öncelik: %s | Durum: %s\r\n"
                     "Polimorfik Ücret / Süre: %.2f TL / %d saat\r\n"
                     "Arayüz CSV Satırı:\r\n%s",
                     gui_tip_adi(k), k->takip_no, gui_tip_adi(k),
                     k->gonderici, k->alici, k->kaynak_sehir, k->hedef_sehir,
                     k->mesafe_km, k->agirlik_kg, gui_oncelik_metin(k->oncelik),
                     gui_durum_metin(k->durum), kargo_ucret_hesapla(k),
                     kargo_teslim_suresi_hesapla(k), csv);
            (void)arayuz_tur_adi(ar);
        }
    }
    wnd_metin_ayarla(st->t5_rapor_cikti, buf);
}

static void aksiyon_csv_kaydet(GuiDurum *st, int bildirim_goster) {
    int rk = dosya_rotalari_kaydet(st->sys->rota_dosyasi, st->sys->graf);
    int kk = dosya_kargolari_kaydet(st->sys->kargo_dosyasi, st->sys->kargo_listesi);
    char msg[640];
    snprintf(msg, sizeof(msg),
             "[KAYIT BAŞARILI] %d rota '%s' ve %d kargo '%s' dosyasına yazıldı.",
             rk >= 0 ? rk : 0, st->sys->rota_dosyasi,
             kk >= 0 ? kk : 0, st->sys->kargo_dosyasi);
    durum_guncelle(st, msg);
    if (bildirim_goster) {
        wchar_t wmsg[640];
        gui_utf8_to_wide(msg, wmsg, 640);
        MessageBoxW(st->ana_pencere, wmsg, L"CSV Kayıt Başarılı", MB_OK | MB_ICONINFORMATION);
    }
}

/* --- Yerlesim (Layout) ve Sekme Yonetimi --- */

static void konuma_koy(HWND h, int x, int y, int w, int hgt) {
    if (h != NULL) {
        MoveWindow(h, x, y, w, hgt, TRUE);
    }
}

static void gui_yerlesim_hesapla(GuiDurum *st) {
    RECT rc;
    int w, h;
    int sb_w = 228;
    int hdr_h = 64;
    int st_h = 28;
    int cx, cy, cw, ch;
    int i;

    GetClientRect(st->ana_pencere, &rc);
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;
    if (w < 800) w = 800;
    if (h < 560) h = 560;

    for (i = 0; i < GUI_SEKME_SAYISI; i++) {
        konuma_koy(st->nav_butonlar[i], 14, 100 + i * 50, sb_w - 28, 42);
    }
    konuma_koy(st->hdr_yenile, w - 230, 15, 96, 34);
    konuma_koy(st->hdr_kaydet, w - 124, 15, 106, 34);
    konuma_koy(st->alt_durum, sb_w + 14, h - st_h + 5, w - sb_w - 28, 18);

    cx = sb_w + 18;
    cy = hdr_h + 16;
    cw = w - sb_w - 36;
    ch = h - hdr_h - st_h - 30;

    /* Tab 0 */
    {
        int list_y = (cw >= 900) ? (cy + 144) : (cy + 180);
        konuma_koy(st->t0_kpi_panel, cx, cy, cw, 92);
        if (cw >= 900) {
            int kutu_w = cw - 520;
            if (kutu_w < 140) kutu_w = 140;
            if (kutu_w > 240) kutu_w = 240;
            konuma_koy(st->t0_arama_mod, cx, cy + 104, 188, 240);
            konuma_koy(st->t0_arama_kutu, cx + 194, cy + 104, kutu_w, 28);
            konuma_koy(st->t0_btn_ara, cx + 200 + kutu_w, cy + 103, 84, 30);
            konuma_koy(st->t0_btn_sifirla, cx + 290 + kutu_w, cy + 103, 62, 30);
            konuma_koy(st->t0_btn_geri_al, cx + cw - 328, cy + 103, 102, 30);
            konuma_koy(st->t0_btn_rota, cx + cw - 218, cy + 103, 108, 30);
            konuma_koy(st->t0_btn_sil, cx + cw - 102, cy + 103, 102, 30);
        } else {
            int kutu_w = cw - 352;
            if (kutu_w < 100) kutu_w = 100;
            konuma_koy(st->t0_arama_mod, cx, cy + 104, 184, 240);
            konuma_koy(st->t0_arama_kutu, cx + 190, cy + 104, kutu_w, 28);
            konuma_koy(st->t0_btn_ara, cx + 196 + kutu_w, cy + 103, 84, 30);
            konuma_koy(st->t0_btn_sifirla, cx + cw - 64, cy + 103, 64, 30);
            konuma_koy(st->t0_btn_geri_al, cx + cw - 328, cy + 140, 102, 30);
            konuma_koy(st->t0_btn_rota, cx + cw - 218, cy + 140, 108, 30);
            konuma_koy(st->t0_btn_sil, cx + cw - 102, cy + 140, 102, 30);
        }
        konuma_koy(st->t0_liste, cx, list_y, cw, ch - (list_y - cy) - 26);
        konuma_koy(st->t0_bilgi, cx, cy + ch - 20, cw, 20);
        if (st->t0_liste != NULL) {
            int sabit_w = 78 + 106 + 118 + 114 + 66 + 82 + 94 + 82 + 64;
            int rota_w = (cw - 24) - sabit_w;
            if (rota_w < 132) rota_w = 132;
            SendMessageW(st->t0_liste, LVM_SETCOLUMNWIDTH, 0, 78);
            SendMessageW(st->t0_liste, LVM_SETCOLUMNWIDTH, 1, 106);
            SendMessageW(st->t0_liste, LVM_SETCOLUMNWIDTH, 2, 118);
            SendMessageW(st->t0_liste, LVM_SETCOLUMNWIDTH, 3, 114);
            SendMessageW(st->t0_liste, LVM_SETCOLUMNWIDTH, 4, rota_w);
            SendMessageW(st->t0_liste, LVM_SETCOLUMNWIDTH, 5, 66);
            SendMessageW(st->t0_liste, LVM_SETCOLUMNWIDTH, 6, 82);
            SendMessageW(st->t0_liste, LVM_SETCOLUMNWIDTH, 7, 94);
            SendMessageW(st->t0_liste, LVM_SETCOLUMNWIDTH, 8, 82);
            SendMessageW(st->t0_liste, LVM_SETCOLUMNWIDTH, 9, 64);
        }
    }

    /* Tab 1 */
    {
        int sol_w = (cw - 18) / 2;
        int sag_x = cx + sol_w + 18;
        int sag_w = cw - sol_w - 18;
        int lx = cx + 18, ix = cx + 178, iw = sol_w - 196;
        int step = (ch < 520) ? 29 : 31;
        int y = cy + 38;
        int half_sag = (sag_w - 40) / 2;
        int heap_icerik_w = sag_w - 56;
        int rota_w = heap_icerik_w - (60 + 72 + 62 + 94 + 68);

        konuma_koy(st->t1_sol_kutu, cx + 14, cy + 10, sol_w - 28, 24);
        konuma_koy(st->t1_sag_kutu, sag_x + 14, cy + 10, sag_w - 28, 24);

        konuma_koy(st->t1_takip_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_takip, ix, y, iw, 24); y += step;
        konuma_koy(st->t1_tip_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_tip, ix, y, iw, 160); y += step;
        konuma_koy(st->t1_gond_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_gond, ix, y, iw, 24); y += step;
        konuma_koy(st->t1_alici_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_alici, ix, y, iw, 24); y += step;
        konuma_koy(st->t1_kaynak_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_kaynak, ix, y, iw, 220); y += step;
        konuma_koy(st->t1_hedef_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_hedef, ix, y, iw, 220); y += step;
        konuma_koy(st->t1_agirlik_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_agirlik, ix, y, iw, 24); y += step;
        konuma_koy(st->t1_oncelik_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_oncelik, ix, y, iw, 140); y += step;
        konuma_koy(st->t1_konum_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_konum, ix, y, iw, 140); y += step;
        konuma_koy(st->t1_ek1_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_ek1, ix, y, iw, 24); y += step;
        konuma_koy(st->t1_ek2_lbl, lx, y + 3, 152, 22); konuma_koy(st->t1_ek2, ix, y, iw, 24); y += step + 3;
        konuma_koy(st->t1_btn_ekle, lx, y, sol_w - 36, 32); y += 38;
        konuma_koy(st->t1_ekle_cikti, lx, y, sol_w - 36, ch - (y - cy) - 12);

        konuma_koy(st->t1_tepe_panel, sag_x + 16, cy + 40, sag_w - 32, 76);
        konuma_koy(st->t1_btn_cikar, sag_x + 16, cy + 124, sag_w - 32, 34);
        konuma_koy(st->t1_btn_teslim, sag_x + 16, cy + 164, half_sag, 32);
        konuma_koy(st->t1_btn_undo, sag_x + 24 + half_sag, cy + 164, half_sag, 32);
        konuma_koy(st->t1_heap_liste, sag_x + 16, cy + 204, sag_w - 32, ch - 330);
        konuma_koy(st->t1_dagitim_log, sag_x + 16, cy + ch - 116, sag_w - 32, 102);

        if (st->t1_heap_liste != NULL) {
            if (rota_w < 92) rota_w = 92;
            SendMessageW(st->t1_heap_liste, LVM_SETCOLUMNWIDTH, 0, 60);
            SendMessageW(st->t1_heap_liste, LVM_SETCOLUMNWIDTH, 1, 72);
            SendMessageW(st->t1_heap_liste, LVM_SETCOLUMNWIDTH, 2, 62);
            SendMessageW(st->t1_heap_liste, LVM_SETCOLUMNWIDTH, 3, 94);
            SendMessageW(st->t1_heap_liste, LVM_SETCOLUMNWIDTH, 4, rota_w);
            SendMessageW(st->t1_heap_liste, LVM_SETCOLUMNWIDTH, 5, 68);
        }
    }

    /* Tab 2 */
    {
        int map_w = (cw * 65) / 100;
        int sag_x = cx + map_w + 16;
        int sag_w = cw - map_w - 16;
        int px = sag_x + 16, pw = sag_w - 32;
        int half_w = (pw - 8) / 2;

        konuma_koy(st->t2_map_canvas, cx, cy, map_w, ch);
        konuma_koy(st->t2_sag_kutu, sag_x + 14, cy + 10, sag_w - 28, 26);

        konuma_koy(st->t2_dij_bas_lbl, px, cy + 42, 114, 22);
        konuma_koy(st->t2_dij_bas, px + 116, cy + 40, pw - 116, 200);
        konuma_koy(st->t2_dij_var_lbl, px, cy + 74, 114, 22);
        konuma_koy(st->t2_dij_var, px + 116, cy + 72, pw - 116, 200);
        konuma_koy(st->t2_btn_dijkstra, px, cy + 106, pw, 32);

        konuma_koy(st->t2_prim_bas_lbl, px, cy + 150, 114, 22);
        konuma_koy(st->t2_prim_bas, px + 116, cy + 148, pw - 116, 200);
        konuma_koy(st->t2_btn_kruskal, px, cy + 182, half_w, 32);
        konuma_koy(st->t2_btn_prim, px + half_w + 8, cy + 182, half_w, 32);
        konuma_koy(st->t2_btn_bfs, px, cy + 220, half_w, 30);
        konuma_koy(st->t2_btn_dfs, px + half_w + 8, cy + 220, half_w, 30);

        konuma_koy(st->t2_sehir1_lbl, px, cy + 262, 76, 22);
        konuma_koy(st->t2_sehir1, px + 78, cy + 260, pw - 78, 25);
        konuma_koy(st->t2_sehir2_lbl, px, cy + 292, 76, 22);
        konuma_koy(st->t2_sehir2, px + 78, cy + 290, pw - 78, 25);
        konuma_koy(st->t2_mesafe_lbl, px, cy + 322, 76, 22);
        konuma_koy(st->t2_mesafe, px + 78, cy + 320, pw - 78, 25);

        konuma_koy(st->t2_btn_sehir_ekle, px, cy + 352, (pw - 12) / 3, 30);
        konuma_koy(st->t2_btn_rota_ekle, px + (pw - 12) / 3 + 6, cy + 352, (pw - 12) / 3, 30);
        konuma_koy(st->t2_btn_rota_sil, px + 2 * ((pw - 12) / 3 + 6), cy + 352, (pw - 12) / 3, 30);

        konuma_koy(st->t2_sonuc_cikti, px, cy + 392, pw, ch - 406);
    }

    /* Tab 3 */
    {
        if (cw >= 960) {
            konuma_koy(st->t3_btn_heap, cx, cy, 98, 34);
            konuma_koy(st->t3_btn_alici_trie, cx + 104, cy, 136, 34);
            konuma_koy(st->t3_btn_sehir_trie, cx + 246, cy, 150, 34);
            konuma_koy(st->t3_btn_hash, cx + 402, cy, 124, 34);
            konuma_koy(st->t3_btn_bst, cx + 532, cy, 116, 34);
            konuma_koy(st->t3_onek_lbl, cx + cw - 314, cy + 7, 88, 22);
            konuma_koy(st->t3_onek_kutu, cx + cw - 222, cy + 3, 106, 28);
            konuma_koy(st->t3_btn_vurgula, cx + cw - 110, cy, 110, 34);
            konuma_koy(st->t3_canvas, cx, cy + 44, cw, ch - 44);
        } else {
            int rem = cw - 24;
            int w0 = (rem * 15) / 100;
            int w1 = (rem * 22) / 100;
            int w2 = (rem * 24) / 100;
            int w3 = (rem * 20) / 100;
            int w4 = rem - (w0 + w1 + w2 + w3);
            konuma_koy(st->t3_btn_heap, cx, cy, w0, 32);
            konuma_koy(st->t3_btn_alici_trie, cx + w0 + 6, cy, w1, 32);
            konuma_koy(st->t3_btn_sehir_trie, cx + w0 + w1 + 12, cy, w2, 32);
            konuma_koy(st->t3_btn_hash, cx + w0 + w1 + w2 + 18, cy, w3, 32);
            konuma_koy(st->t3_btn_bst, cx + w0 + w1 + w2 + w3 + 24, cy, w4, 32);
            konuma_koy(st->t3_onek_lbl, cx, cy + 42, 88, 22);
            konuma_koy(st->t3_onek_kutu, cx + 92, cy + 39, 150, 28);
            konuma_koy(st->t3_btn_vurgula, cx + 250, cy + 37, 116, 32);
            konuma_koy(st->t3_canvas, cx, cy + 78, cw, ch - 78);
        }
    }

    /* Tab 4 */
    {
        int genis = (cw >= 950);
        int ust_h = genis ? 128 : 162;
        int alt_y = cy + ust_h + 14;
        int alt_h = ch - ust_h - 14;
        int sol_w = (cw * 54) / 100;

        konuma_koy(st->t4_ust_kutu, cx + 14, cy + 8, cw - 28, 24);
        konuma_koy(st->t4_algo_lbl, cx + 16, cy + 40, 72, 22);
        konuma_koy(st->t4_algo, cx + 90, cy + 38, 166, 160);
        konuma_koy(st->t4_kriter_lbl, cx + 266, cy + 40, 50, 22);
        konuma_koy(st->t4_kriter, cx + 318, cy + 38, 160, 180);
        konuma_koy(st->t4_btn_sirala, cx + 488, cy + 36, 120, 30);

        if (genis) {
            konuma_koy(st->t4_btn_csv_yukle, cx + cw - 294, cy + 36, 138, 30);
            konuma_koy(st->t4_btn_deney, cx + cw - 148, cy + 36, 132, 30);
            konuma_koy(st->t4_sirala_sonuc, cx + 16, cy + 74, cw - 32, 44);
        } else {
            konuma_koy(st->t4_btn_csv_yukle, cx + 16, cy + 72, 144, 30);
            konuma_koy(st->t4_btn_deney, cx + 168, cy + 72, 140, 30);
            konuma_koy(st->t4_sirala_sonuc, cx + 16, cy + 108, cw - 32, 44);
        }

        konuma_koy(st->t4_grafik_canvas, cx, alt_y, sol_w, alt_h);
        konuma_koy(st->t4_perf_liste, cx + sol_w + 16, alt_y, cw - sol_w - 16, alt_h);
    }

    /* Tab 5 */
    {
        int sol_w = (cw - 18) / 2;
        konuma_koy(st->t5_sol_kutu, cx + 14, cy + 10, sol_w - 28, 26);

        if (sol_w >= 460) {
            konuma_koy(st->t5_takip_lbl, cx + 18, cy + 50, 70, 22);
            konuma_koy(st->t5_takip, cx + 92, cy + 47, 120, 27);
            konuma_koy(st->t5_btn_kargo_rapor, cx + 220, cy + 45, 114, 30);
            konuma_koy(st->t5_btn_graf_rapor, cx + 340, cy + 45, 108, 30);
            konuma_koy(st->t5_rapor_cikti, cx + 18, cy + 90, sol_w - 36, ch - 108);
        } else {
            int btn_w = (sol_w - 42) / 2;
            konuma_koy(st->t5_takip_lbl, cx + 18, cy + 46, 70, 22);
            konuma_koy(st->t5_takip, cx + 92, cy + 43, sol_w - 110, 27);
            konuma_koy(st->t5_btn_kargo_rapor, cx + 18, cy + 78, btn_w, 30);
            konuma_koy(st->t5_btn_graf_rapor, cx + 24 + btn_w, cy + 78, btn_w, 30);
            konuma_koy(st->t5_rapor_cikti, cx + 18, cy + 118, sol_w - 36, ch - 136);
        }

        konuma_koy(st->t5_sistem_panel, cx + sol_w + 18, cy, cw - sol_w - 18, ch);
    }
}

static void goster_gizle_grubu(HWND *list, size_t n, int cmd) {
    size_t i;
    for (i = 0; i < n; i++) {
        if (list[i] != NULL) {
            ShowWindow(list[i], cmd);
        }
    }
}

static void gui_sekme_degistir(GuiDurum *st, int yeni_sekme) {
    HWND tab0[] = {
        st->t0_kpi_panel, st->t0_arama_mod, st->t0_arama_kutu,
        st->t0_btn_ara, st->t0_btn_sifirla, st->t0_btn_geri_al,
        st->t0_btn_sil, st->t0_btn_rota, st->t0_liste, st->t0_bilgi
    };
    HWND tab1[] = {
        st->t1_sol_kutu, st->t1_sag_kutu, st->t1_takip_lbl, st->t1_takip,
        st->t1_tip_lbl, st->t1_tip, st->t1_gond_lbl, st->t1_gond,
        st->t1_alici_lbl, st->t1_alici, st->t1_kaynak_lbl, st->t1_kaynak,
        st->t1_hedef_lbl, st->t1_hedef, st->t1_agirlik_lbl, st->t1_agirlik,
        st->t1_oncelik_lbl, st->t1_oncelik, st->t1_konum_lbl, st->t1_konum,
        st->t1_ek1_lbl, st->t1_ek1, st->t1_ek2_lbl, st->t1_ek2,
        st->t1_btn_ekle, st->t1_ekle_cikti, st->t1_tepe_panel, st->t1_btn_cikar,
        st->t1_btn_teslim, st->t1_btn_undo, st->t1_heap_liste, st->t1_dagitim_log
    };
    HWND tab2[] = {
        st->t2_map_canvas, st->t2_sag_kutu, st->t2_dij_bas_lbl, st->t2_dij_bas,
        st->t2_dij_var_lbl, st->t2_dij_var, st->t2_btn_dijkstra,
        st->t2_prim_bas_lbl, st->t2_prim_bas, st->t2_btn_kruskal, st->t2_btn_prim,
        st->t2_btn_bfs, st->t2_btn_dfs,
        st->t2_sehir1_lbl, st->t2_sehir1, st->t2_sehir2_lbl, st->t2_sehir2,
        st->t2_mesafe_lbl, st->t2_mesafe, st->t2_btn_sehir_ekle,
        st->t2_btn_rota_ekle, st->t2_btn_rota_sil, st->t2_sonuc_cikti
    };
    HWND tab3[] = {
        st->t3_btn_heap, st->t3_btn_alici_trie, st->t3_btn_sehir_trie,
        st->t3_btn_hash, st->t3_btn_bst, st->t3_onek_lbl, st->t3_onek_kutu,
        st->t3_btn_vurgula, st->t3_canvas
    };
    HWND tab4[] = {
        st->t4_ust_kutu, st->t4_algo_lbl, st->t4_algo, st->t4_kriter_lbl,
        st->t4_kriter, st->t4_btn_sirala, st->t4_btn_deney,
        st->t4_btn_csv_yukle, st->t4_sirala_sonuc, st->t4_grafik_canvas,
        st->t4_perf_liste
    };
    HWND tab5[] = {
        st->t5_sol_kutu, st->t5_takip_lbl, st->t5_takip,
        st->t5_btn_kargo_rapor, st->t5_btn_graf_rapor,
        st->t5_rapor_cikti, st->t5_sistem_panel
    };
    int i;

    st->aktif_sekme = yeni_sekme;

    goster_gizle_grubu(tab0, sizeof(tab0) / sizeof(tab0[0]), yeni_sekme == 0 ? SW_SHOW : SW_HIDE);
    goster_gizle_grubu(tab1, sizeof(tab1) / sizeof(tab1[0]), yeni_sekme == 1 ? SW_SHOW : SW_HIDE);
    goster_gizle_grubu(tab2, sizeof(tab2) / sizeof(tab2[0]), yeni_sekme == 2 ? SW_SHOW : SW_HIDE);
    goster_gizle_grubu(tab3, sizeof(tab3) / sizeof(tab3[0]), yeni_sekme == 3 ? SW_SHOW : SW_HIDE);
    goster_gizle_grubu(tab4, sizeof(tab4) / sizeof(tab4[0]), yeni_sekme == 4 ? SW_SHOW : SW_HIDE);
    goster_gizle_grubu(tab5, sizeof(tab5) / sizeof(tab5[0]), yeni_sekme == 5 ? SW_SHOW : SW_HIDE);

    for (i = 0; i < GUI_SEKME_SAYISI; i++) {
        InvalidateRect(st->nav_butonlar[i], NULL, FALSE);
    }
    InvalidateRect(st->ana_pencere, NULL, TRUE);
}

/* --- Ozel Tuval Penceresi (Cift Tamponlu ZERO-Flicker Cizim) --- */

static LRESULT CALLBACK tuval_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    GuiDurum *st = (GuiDurum *)(UINT_PTR)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    if (msg == WM_ERASEBKGND) {
        return 1;
    }

    if (msg == WM_PAINT && st != NULL) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        int w, h;
        HDC mem_dc;
        HBITMAP mem_bmp, old_bmp;
        int id = GetDlgCtrlID(hwnd);

        GetClientRect(hwnd, &rc);
        w = rc.right - rc.left;
        h = rc.bottom - rc.top;
        mem_dc = CreateCompatibleDC(hdc);
        mem_bmp = CreateCompatibleBitmap(hdc, w > 0 ? w : 1, h > 0 ? h : 1);
        old_bmp = (HBITMAP)SelectObject(mem_dc, mem_bmp);

        FillRect(mem_dc, &rc, (id == ID_T1_TEPE_PANEL) ? st->firca_beyaz : st->firca_arka);

        if (id == ID_T0_KPI_PANEL) {
            gui_ciz_kpi_kartlari(mem_dc, rc, st);
        } else if (id == ID_T1_TEPE_PANEL) {
            gui_ciz_tepe_kargo_karti(mem_dc, rc, st);
        } else if (id == ID_T2_MAP_CANVAS) {
            gui_ciz_graf_harita(mem_dc, rc, st);
        } else if (id == ID_T3_CANVAS) {
            gui_ciz_agac_ve_hash(mem_dc, rc, st);
        } else if (id == ID_T4_GRAFIK_CANVAS) {
            gui_ciz_performans_grafigi(mem_dc, rc, st);
        } else if (id == ID_T5_SISTEM_PANEL) {
            gui_ciz_sistem_ozeti(mem_dc, rc, st);
        }

        BitBlt(hdc, 0, 0, w, h, mem_dc, 0, 0, SRCCOPY);
        SelectObject(mem_dc, old_bmp);
        DeleteObject(mem_bmp);
        DeleteDC(mem_dc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static HWND tuval_olustur(GuiDurum *st, int id) {
    HWND h = CreateWindowExW(0, SINIF_TUVAL, L"", WS_CHILD,
                             0, 0, 100, 100, st->ana_pencere,
                             (HMENU)(UINT_PTR)id, GetModuleHandleW(NULL), NULL);
    SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)(UINT_PTR)st);
    return h;
}

/* --- Owner-Draw Modern Buton ve Sidebar Cizimi --- */

static void owner_draw_ciz(const GuiDurum *st, const DRAWITEMSTRUCT *dis) {
    int id = (int)dis->CtlID;
    RECT rc = dis->rcItem;
    HDC hdc = dis->hDC;
    int basili = (dis->itemState & ODS_SELECTED) != 0;

    if (id >= ID_NAV_BASE && id < ID_NAV_BASE + GUI_SEKME_SAYISI) {
        int sek = id - ID_NAV_BASE;
        int aktif = (sek == st->aktif_sekme);
        COLORREF bg = aktif ? RENK_BORDO : (basili ? RENK_SIDEBAR_HOVER : RENK_SIDEBAR_BG);
        COLORREF txt_c = aktif ? RGB(255, 255, 255) : RGB(203, 213, 225);
        HBRUSH sb = CreateSolidBrush(RENK_SIDEBAR_BG);
        FillRect(hdc, &rc, sb);
        DeleteObject(sb);

        gui_yuvarlak_kutu_ciz(hdc, rc, bg, bg, 10);
        if (aktif) {
            RECT ind = { rc.left + 4, rc.top + 8, rc.left + 8, rc.bottom - 8 };
            HBRUSH ib = CreateSolidBrush(RGB(254, 202, 202));
            FillRect(hdc, &ind, ib);
            DeleteObject(ib);
        }
        {
            RECT tr = { rc.left + 12, rc.top, rc.right - 8, rc.bottom };
            gui_metin_yaz_utf8(hdc, tr, NAV_ETIKETLERI[sek],
                               DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                               txt_c, aktif ? st->font_kalin : st->font_normal);
        }
        return;
    }

    {
        wchar_t wmetin[128];
        char u8[128];
        COLORREF dolgu = RGB(241, 245, 249);
        COLORREF kenar = RGB(203, 213, 225);
        COLORREF yazi = RENK_METIN_KOYU;

        GetWindowTextW(dis->hwndItem, wmetin, 128);
        gui_wide_to_utf8(wmetin, u8, sizeof(u8));

        if (id == ID_T0_BTN_ARA || id == ID_T1_BTN_EKLE || id == ID_T2_BTN_DIJKSTRA ||
            id == ID_T4_BTN_SIRALA || id == ID_T5_BTN_KARGO_RAPOR || id == ID_T3_BTN_VURGULA) {
            dolgu = basili ? RENK_BORDO_KOYU : RENK_BORDO;
            kenar = RENK_BORDO_KOYU;
            yazi = RGB(255, 255, 255);
        } else if (id == ID_HDR_KAYDET || id == ID_T2_BTN_PRIM || id == ID_T4_BTN_DENEY ||
                   id == ID_T5_BTN_GRAF_RAPOR) {
            dolgu = RENK_TEAL;
            kenar = RENK_TEAL;
            yazi = RGB(255, 255, 255);
        } else if (id == ID_T1_BTN_CIKAR || id == ID_T2_BTN_KRUSKAL || id == ID_T1_BTN_TESLIM) {
            dolgu = RENK_ZUMRUT;
            kenar = RENK_ZUMRUT;
            yazi = RGB(255, 255, 255);
        } else if (id == ID_T0_BTN_SIL || id == ID_T2_BTN_ROTA_SIL) {
            dolgu = RENK_KIRMIZI;
            kenar = RENK_KIRMIZI;
            yazi = RGB(255, 255, 255);
        } else if (id == ID_T0_BTN_GERI_AL || id == ID_T1_BTN_UNDO) {
            dolgu = RENK_TURUNCU;
            kenar = RENK_TURUNCU;
            yazi = RGB(255, 255, 255);
        } else if (id == ID_T2_BTN_BFS || id == ID_T2_BTN_DFS) {
            dolgu = RENK_MOR;
            kenar = RENK_MOR;
            yazi = RGB(255, 255, 255);
        } else if (id == ID_T0_BTN_ROTA || id == ID_T2_BTN_SEHIR_EKLE || id == ID_T2_BTN_ROTA_EKLE) {
            dolgu = RENK_MAVI;
            kenar = RENK_MAVI;
            yazi = RGB(255, 255, 255);
        } else if ((id >= ID_T3_BTN_HEAP && id <= ID_T3_BTN_HASH) || id == ID_T3_BTN_BST) {
            int hedef_mod = (id == ID_T3_BTN_BST) ? 4 : (id - ID_T3_BTN_HEAP);
            int aktif = (hedef_mod == st->gorsel_mod);
            dolgu = aktif ? RENK_SIDEBAR_BG : RGB(255, 255, 255);
            kenar = aktif ? RENK_SIDEBAR_BG : RGB(203, 213, 225);
            yazi = aktif ? RGB(255, 255, 255) : RENK_METIN_KOYU;
        }

        if (basili) {
            OffsetRect(&rc, 0, 1);
        }
        gui_yuvarlak_kutu_ciz(hdc, rc, dolgu, kenar, 8);
        gui_metin_yaz_utf8(hdc, rc, u8, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                           yazi, st->font_kalin);
    }
}

/* --- Tum Kontrolleri Olusturma --- */

static void kontrolleri_olustur(GuiDurum *st) {
    HWND p = st->ana_pencere;
    int i;
    DWORD btn_st = WS_VISIBLE | BS_OWNERDRAW;
    DWORD lbl_st = SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX;
    DWORD edt_st = WS_BORDER | ES_AUTOHSCROLL;
    DWORD ro_st = WS_BORDER | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL;
    DWORD cb_drop = CBS_DROPDOWNLIST | WS_VSCROLL;
    DWORD cb_edit = CBS_DROPDOWN | WS_VSCROLL;

    for (i = 0; i < GUI_SEKME_SAYISI; i++) {
        st->nav_butonlar[i] = kontrol_olustur(p, L"BUTTON", NAV_ETIKETLERI[i],
                                              btn_st, 0, ID_NAV_BASE + i, st->font_normal);
    }

    st->hdr_yenile = kontrol_olustur(p, L"BUTTON", "Yenile", btn_st, 0, ID_HDR_YENILE, st->font_kalin);
    st->hdr_kaydet = kontrol_olustur(p, L"BUTTON", "CSV Kaydet", btn_st, 0, ID_HDR_KAYDET, st->font_kalin);
    st->alt_durum = kontrol_olustur(p, L"STATIC", "[HAZIR] Sistem yüklendi.",
                                    WS_VISIBLE | lbl_st, 0, 999, st->font_kucuk);

    /* Tab 0 */
    st->t0_kpi_panel = tuval_olustur(st, ID_T0_KPI_PANEL);
    st->t0_arama_mod = kontrol_olustur(p, L"COMBOBOX", "", cb_drop, 0, ID_T0_ARAMA_MOD, st->font_normal);
    cb_ekle_utf8(st->t0_arama_mod, "Hash: Takip No O(1)");
    cb_ekle_utf8(st->t0_arama_mod, "İkili Arama: Takip No O(log n)");
    cb_ekle_utf8(st->t0_arama_mod, "Trie: Alıcı Öneki O(L)");
    cb_ekle_utf8(st->t0_arama_mod, "Trie: Şehir Öneki O(L)");
    cb_ekle_utf8(st->t0_arama_mod, "BST: Ağırlık (örn. 5-15)");
    cb_ekle_utf8(st->t0_arama_mod, "Tüm Kayıtlar (Liste)");
    cb_ekle_utf8(st->t0_arama_mod, "Durum: Beklemede");
    cb_ekle_utf8(st->t0_arama_mod, "Durum: Dağıtımda");
    cb_ekle_utf8(st->t0_arama_mod, "Durum: Teslim Edildi");
    SendMessageW(st->t0_arama_mod, CB_SETCURSEL, 5, 0);

    st->t0_arama_kutu = kontrol_olustur(p, L"EDIT", "", edt_st, 0, ID_T0_ARAMA_KUTU, st->font_normal);
    SendMessageW(st->t0_arama_kutu, EM_SETCUEBANNER, TRUE, (LPARAM)L"TRK10001, Ayşe, 5-15 veya 4.5 TRK10001...");
    edit_enter_bagla(st->t0_arama_kutu);
    st->t0_btn_ara = kontrol_olustur(p, L"BUTTON", "Ara / Filtre", BS_OWNERDRAW, 0, ID_T0_BTN_ARA, st->font_kalin);
    st->t0_btn_sifirla = kontrol_olustur(p, L"BUTTON", "Tümü", BS_OWNERDRAW, 0, ID_T0_BTN_SIFIRLA, st->font_kalin);
    st->t0_btn_geri_al = kontrol_olustur(p, L"BUTTON", "Geri Al (Undo)", BS_OWNERDRAW, 0, ID_T0_BTN_GERI_AL, st->font_kalin);
    st->t0_btn_rota = kontrol_olustur(p, L"BUTTON", "Rotasını Çiz", BS_OWNERDRAW, 0, ID_T0_BTN_ROTA, st->font_kalin);
    st->t0_btn_sil = kontrol_olustur(p, L"BUTTON", "Seçiliyi Sil", BS_OWNERDRAW, 0, ID_T0_BTN_SIL, st->font_kalin);

    st->t0_liste = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                   WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                   0, 0, 100, 100, p, (HMENU)(UINT_PTR)ID_T0_LISTE,
                                   GetModuleHandleW(NULL), NULL);
    SendMessageW(st->t0_liste, WM_SETFONT, (WPARAM)st->font_normal, TRUE);
    SendMessageW(st->t0_liste, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    lv_sutun_ekle(st->t0_liste, 0, "Takip No", 86);
    lv_sutun_ekle(st->t0_liste, 1, "Kargo Tipi", 112);
    lv_sutun_ekle(st->t0_liste, 2, "Gönderici", 120);
    lv_sutun_ekle(st->t0_liste, 3, "Alıcı", 120);
    lv_sutun_ekle(st->t0_liste, 4, "Rota", 162);
    lv_sutun_ekle(st->t0_liste, 5, "Ağırlık", 72);
    lv_sutun_ekle(st->t0_liste, 6, "Öncelik", 78);
    lv_sutun_ekle(st->t0_liste, 7, "Durum", 98);
    lv_sutun_ekle(st->t0_liste, 8, "Ücret", 86);
    lv_sutun_ekle(st->t0_liste, 9, "Süre", 72);

    st->t0_bilgi = kontrol_olustur(p, L"STATIC", "", lbl_st, 0, ID_T0_BILGI, st->font_kucuk);

    /* Tab 1 */
    st->t1_sol_kutu = kontrol_olustur(p, L"STATIC", "  Yeni Kargo Kaydı (Polimorfik 3 Alt Sınıf)", lbl_st, 0, 0, st->font_kart_baslik);
    st->t1_sag_kutu = kontrol_olustur(p, L"STATIC", "  Min-Heap Öncelik Kuyruğu ve Dağıtıma Çıkar", lbl_st, 0, 0, st->font_kart_baslik);
    st->t1_takip_lbl = kontrol_olustur(p, L"STATIC", "Takip No (OTO=Oto):", lbl_st, 0, 0, st->font_normal);
    st->t1_takip = kontrol_olustur(p, L"EDIT", "OTO", edt_st, 0, ID_T1_TAKIP, st->font_normal);
    st->t1_tip_lbl = kontrol_olustur(p, L"STATIC", "Kargo Tipi:", lbl_st, 0, 0, st->font_normal);
    st->t1_tip = kontrol_olustur(p, L"COMBOBOX", "", cb_drop, 0, ID_T1_TIP, st->font_normal);
    cb_ekle_utf8(st->t1_tip, "Standart Kargo");
    cb_ekle_utf8(st->t1_tip, "Ekspres Kargo");
    cb_ekle_utf8(st->t1_tip, "Kırılabilir Kargo");
    SendMessageW(st->t1_tip, CB_SETCURSEL, 1, 0);

    st->t1_gond_lbl = kontrol_olustur(p, L"STATIC", "Gönderici:", lbl_st, 0, 0, st->font_normal);
    st->t1_gond = kontrol_olustur(p, L"EDIT", "Sudem Kavuzkoz", edt_st, 0, ID_T1_GONDERICI, st->font_normal);
    st->t1_alici_lbl = kontrol_olustur(p, L"STATIC", "Alıcı:", lbl_st, 0, 0, st->font_normal);
    st->t1_alici = kontrol_olustur(p, L"EDIT", "Ayşe Kaya", edt_st, 0, ID_T1_ALICI, st->font_normal);
    st->t1_kaynak_lbl = kontrol_olustur(p, L"STATIC", "Kaynak Şehir:", lbl_st, 0, 0, st->font_normal);
    st->t1_kaynak = kontrol_olustur(p, L"COMBOBOX", "", cb_edit, 0, ID_T1_KAYNAK, st->font_normal);
    st->t1_hedef_lbl = kontrol_olustur(p, L"STATIC", "Hedef Şehir:", lbl_st, 0, 0, st->font_normal);
    st->t1_hedef = kontrol_olustur(p, L"COMBOBOX", "", cb_edit, 0, ID_T1_HEDEF, st->font_normal);
    st->t1_agirlik_lbl = kontrol_olustur(p, L"STATIC", "Ağırlık (kg):", lbl_st, 0, 0, st->font_normal);
    st->t1_agirlik = kontrol_olustur(p, L"EDIT", "4.5", edt_st, 0, ID_T1_AGIRLIK, st->font_normal);
    st->t1_oncelik_lbl = kontrol_olustur(p, L"STATIC", "Öncelik Seviyesi:", lbl_st, 0, 0, st->font_normal);
    st->t1_oncelik = kontrol_olustur(p, L"COMBOBOX", "", cb_drop, 0, ID_T1_ONCELIK, st->font_normal);
    cb_ekle_utf8(st->t1_oncelik, "1 - Acil");
    cb_ekle_utf8(st->t1_oncelik, "2 - Yüksek");
    cb_ekle_utf8(st->t1_oncelik, "3 - Normal");
    SendMessageW(st->t1_oncelik, CB_SETCURSEL, 0, 0);

    st->t1_konum_lbl = kontrol_olustur(p, L"STATIC", "Liste Konumu:", lbl_st, 0, 0, st->font_normal);
    st->t1_konum = kontrol_olustur(p, L"COMBOBOX", "", cb_drop, 0, ID_T1_KONUM, st->font_normal);
    cb_ekle_utf8(st->t1_konum, "Sona Ekle O(1)");
    cb_ekle_utf8(st->t1_konum, "Başa Ekle O(1)");
    cb_ekle_utf8(st->t1_konum, "Araya (Orta) Ekle");
    SendMessageW(st->t1_konum, CB_SETCURSEL, 0, 0);

    st->t1_ek1_lbl = kontrol_olustur(p, L"STATIC", "Hız Katsayısı:", lbl_st, 0, ID_T1_EK1_LBL, st->font_normal);
    st->t1_ek1 = kontrol_olustur(p, L"EDIT", "2.0", edt_st, 0, ID_T1_EK1, st->font_normal);
    st->t1_ek2_lbl = kontrol_olustur(p, L"STATIC", "Garanti (Saat):", lbl_st, 0, ID_T1_EK2_LBL, st->font_normal);
    st->t1_ek2 = kontrol_olustur(p, L"EDIT", "12", edt_st, 0, ID_T1_EK2, st->font_normal);
    st->t1_btn_ekle = kontrol_olustur(p, L"BUTTON", "Kargo Oluştur ve Tüm Yapılara Ekle", BS_OWNERDRAW, 0, ID_T1_BTN_EKLE, st->font_kalin);
    st->t1_ekle_cikti = kontrol_olustur(p, L"EDIT", "Formu doldurup yeni kargo oluşturabilirsiniz.", ro_st, 0, ID_T1_EKLE_CIKTI, st->font_normal);

    st->t1_tepe_panel = tuval_olustur(st, ID_T1_TEPE_PANEL);
    st->t1_btn_cikar = kontrol_olustur(p, L"BUTTON", "En Öncelikliyi Dağıtıma Çıkar (Min-Heap -> FIFO)", BS_OWNERDRAW, 0, ID_T1_BTN_CIKAR, st->font_kalin);
    st->t1_btn_teslim = kontrol_olustur(p, L"BUTTON", "Teslim Et (FIFO Dequeue)", BS_OWNERDRAW, 0, ID_T1_BTN_TESLIM, st->font_kucuk);
    st->t1_btn_undo = kontrol_olustur(p, L"BUTTON", "Geri Al (Stack Pop)", BS_OWNERDRAW, 0, ID_T1_BTN_UNDO, st->font_kucuk);
    st->t1_heap_liste = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                        WS_CHILD | LVS_REPORT | LVS_SINGLESEL,
                                        0, 0, 100, 100, p, (HMENU)(UINT_PTR)ID_T1_HEAP_LISTE,
                                        GetModuleHandleW(NULL), NULL);
    SendMessageW(st->t1_heap_liste, WM_SETFONT, (WPARAM)st->font_kucuk, TRUE);
    SendMessageW(st->t1_heap_liste, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    lv_sutun_ekle(st->t1_heap_liste, 0, "Heap İndis", 60);
    lv_sutun_ekle(st->t1_heap_liste, 1, "Takip No", 72);
    lv_sutun_ekle(st->t1_heap_liste, 2, "Öncelik", 62);
    lv_sutun_ekle(st->t1_heap_liste, 3, "Tip", 94);
    lv_sutun_ekle(st->t1_heap_liste, 4, "Rota", 110);
    lv_sutun_ekle(st->t1_heap_liste, 5, "Ücret", 68);
    st->t1_dagitim_log = kontrol_olustur(p, L"EDIT", "Extract-Min ile çıkarılan kargo ve Dijkstra rotası burada görüntülenir.", ro_st, 0, ID_T1_DAGITIM_LOG, st->font_normal);
    t1_tip_etiketleri_guncelle(st);

    /* Tab 2 */
    st->t2_map_canvas = tuval_olustur(st, ID_T2_MAP_CANVAS);
    st->t2_sag_kutu = kontrol_olustur(p, L"STATIC", "  Rota Optimizasyonu & Ağ Yönetimi", lbl_st, 0, 0, st->font_kart_baslik);
    st->t2_dij_bas_lbl = kontrol_olustur(p, L"STATIC", "Başlangıç Şehri:", lbl_st, 0, 0, st->font_normal);
    st->t2_dij_bas = kontrol_olustur(p, L"COMBOBOX", "", cb_drop, 0, ID_T2_DIJ_BAS, st->font_normal);
    st->t2_dij_var_lbl = kontrol_olustur(p, L"STATIC", "Varış Şehri:", lbl_st, 0, 0, st->font_normal);
    st->t2_dij_var = kontrol_olustur(p, L"COMBOBOX", "", cb_drop, 0, ID_T2_DIJ_VAR, st->font_normal);
    st->t2_btn_dijkstra = kontrol_olustur(p, L"BUTTON", "Dijkstra En Kısa Yol Hesapla", BS_OWNERDRAW, 0, ID_T2_BTN_DIJKSTRA, st->font_kalin);
    st->t2_prim_bas_lbl = kontrol_olustur(p, L"STATIC", "Prim/BFS/DFS:", lbl_st, 0, 0, st->font_normal);
    st->t2_prim_bas = kontrol_olustur(p, L"COMBOBOX", "", cb_drop, 0, ID_T2_PRIM_BAS, st->font_normal);
    st->t2_btn_kruskal = kontrol_olustur(p, L"BUTTON", "Kruskal MST", BS_OWNERDRAW, 0, ID_T2_BTN_KRUSKAL, st->font_kalin);
    st->t2_btn_prim = kontrol_olustur(p, L"BUTTON", "Prim MST", BS_OWNERDRAW, 0, ID_T2_BTN_PRIM, st->font_kalin);
    st->t2_btn_bfs = kontrol_olustur(p, L"BUTTON", "BFS Dolaşma", BS_OWNERDRAW, 0, ID_T2_BTN_BFS, st->font_kalin);
    st->t2_btn_dfs = kontrol_olustur(p, L"BUTTON", "DFS Dolaşma", BS_OWNERDRAW, 0, ID_T2_BTN_DFS, st->font_kalin);
    st->t2_sehir1_lbl = kontrol_olustur(p, L"STATIC", "Şehir 1:", lbl_st, 0, 0, st->font_normal);
    st->t2_sehir1 = kontrol_olustur(p, L"EDIT", "Erzurum", edt_st, 0, ID_T2_SEHIR1, st->font_normal);
    st->t2_sehir2_lbl = kontrol_olustur(p, L"STATIC", "Şehir 2:", lbl_st, 0, 0, st->font_normal);
    st->t2_sehir2 = kontrol_olustur(p, L"EDIT", "Trabzon", edt_st, 0, ID_T2_SEHIR2, st->font_normal);
    st->t2_mesafe_lbl = kontrol_olustur(p, L"STATIC", "Mesafe:", lbl_st, 0, 0, st->font_normal);
    st->t2_mesafe = kontrol_olustur(p, L"EDIT", "290", edt_st, 0, ID_T2_MESAFE, st->font_normal);
    st->t2_btn_sehir_ekle = kontrol_olustur(p, L"BUTTON", "Şehir Ekle", BS_OWNERDRAW, 0, ID_T2_BTN_SEHIR_EKLE, st->font_kalin);
    st->t2_btn_rota_ekle = kontrol_olustur(p, L"BUTTON", "Rota Ekle", BS_OWNERDRAW, 0, ID_T2_BTN_ROTA_EKLE, st->font_kalin);
    st->t2_btn_rota_sil = kontrol_olustur(p, L"BUTTON", "Rota Sil", BS_OWNERDRAW, 0, ID_T2_BTN_ROTA_SIL, st->font_kalin);
    st->t2_sonuc_cikti = kontrol_olustur(p, L"EDIT", "Dijkstra veya Kruskal/Prim sonuç detayları burada görünür.", ro_st, 0, ID_T2_SONUC_CIKTI, st->font_mono);

    /* Tab 3 */
    st->t3_btn_heap = kontrol_olustur(p, L"BUTTON", "1. Min-Heap", BS_OWNERDRAW, 0, ID_T3_BTN_HEAP, st->font_kalin);
    st->t3_btn_alici_trie = kontrol_olustur(p, L"BUTTON", "2. Alıcı Adı (Trie)", BS_OWNERDRAW, 0, ID_T3_BTN_ALICI_TRIE, st->font_kalin);
    st->t3_btn_sehir_trie = kontrol_olustur(p, L"BUTTON", "3. Hedef Şehir (Trie)", BS_OWNERDRAW, 0, ID_T3_BTN_SEHIR_TRIE, st->font_kalin);
    st->t3_btn_hash = kontrol_olustur(p, L"BUTTON", "4. Hash Kovaları", BS_OWNERDRAW, 0, ID_T3_BTN_HASH, st->font_kalin);
    st->t3_btn_bst = kontrol_olustur(p, L"BUTTON", "5. Ağırlık BST", BS_OWNERDRAW, 0, ID_T3_BTN_BST, st->font_kalin);
    st->t3_onek_lbl = kontrol_olustur(p, L"STATIC", "Trie Öneki:", lbl_st, 0, 0, st->font_kalin);
    st->t3_onek_kutu = kontrol_olustur(p, L"EDIT", "Ayşe", edt_st, 0, ID_T3_ONEK_KUTU, st->font_normal);
    edit_enter_bagla(st->t3_onek_kutu);
    st->t3_btn_vurgula = kontrol_olustur(p, L"BUTTON", "Önek Vurgula", BS_OWNERDRAW, 0, ID_T3_BTN_VURGULA, st->font_kalin);
    st->t3_canvas = tuval_olustur(st, ID_T3_CANVAS);

    /* Tab 4 */
    st->t4_ust_kutu = kontrol_olustur(p, L"STATIC", "  Sıralama Algoritmaları & 1k-10k-100k Deneysel Karşılaştırma", lbl_st, 0, 0, st->font_kart_baslik);
    st->t4_algo_lbl = kontrol_olustur(p, L"STATIC", "Algoritma:", lbl_st, 0, 0, st->font_normal);
    st->t4_algo = kontrol_olustur(p, L"COMBOBOX", "", cb_drop, 0, ID_T4_ALGO, st->font_normal);
    cb_ekle_utf8(st->t4_algo, "InsertionSort O(n^2)");
    cb_ekle_utf8(st->t4_algo, "QuickSort O(n log n)");
    cb_ekle_utf8(st->t4_algo, "MergeSort O(n log n)");
    cb_ekle_utf8(st->t4_algo, "HeapSort O(n log n)");
    SendMessageW(st->t4_algo, CB_SETCURSEL, 2, 0);

    st->t4_kriter_lbl = kontrol_olustur(p, L"STATIC", "Kriter:", lbl_st, 0, 0, st->font_normal);
    st->t4_kriter = kontrol_olustur(p, L"COMBOBOX", "", cb_drop, 0, ID_T4_KRITER, st->font_normal);
    cb_ekle_utf8(st->t4_kriter, "Ücret (Artan)");
    cb_ekle_utf8(st->t4_kriter, "Ücret (Azalan)");
    cb_ekle_utf8(st->t4_kriter, "Ağırlık (Artan)");
    cb_ekle_utf8(st->t4_kriter, "Takip No (Artan)");
    cb_ekle_utf8(st->t4_kriter, "Öncelik (Acil->Normal)");
    SendMessageW(st->t4_kriter, CB_SETCURSEL, 0, 0);

    st->t4_btn_sirala = kontrol_olustur(p, L"BUTTON", "Listeyi Sırala", BS_OWNERDRAW, 0, ID_T4_BTN_SIRALA, st->font_kalin);
    st->t4_btn_csv_yukle = kontrol_olustur(p, L"BUTTON", "CSV Sonuç Yükle", BS_OWNERDRAW, 0, ID_T4_BTN_CSV_YUKLE, st->font_kalin);
    st->t4_btn_deney = kontrol_olustur(p, L"BUTTON", "Yeni Deney (100k)", BS_OWNERDRAW, 0, ID_T4_BTN_DENEY, st->font_kalin);
    st->t4_sirala_sonuc = kontrol_olustur(p, L"EDIT", "Seçilen sıralama algoritmasının süre, karşılaştırma ve taşıma sonucu burada görünür.", ro_st, 0, ID_T4_SIRALA_SONUC, st->font_normal);
    st->t4_grafik_canvas = tuval_olustur(st, ID_T4_GRAFIK_CANVAS);

    st->t4_perf_liste = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                        WS_CHILD | LVS_REPORT | LVS_SINGLESEL,
                                        0, 0, 100, 100, p, (HMENU)(UINT_PTR)ID_T4_PERF_LISTE,
                                        GetModuleHandleW(NULL), NULL);
    SendMessageW(st->t4_perf_liste, WM_SETFONT, (WPARAM)st->font_kucuk, TRUE);
    SendMessageW(st->t4_perf_liste, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    lv_sutun_ekle(st->t4_perf_liste, 0, "Ölçek (N)", 64);
    lv_sutun_ekle(st->t4_perf_liste, 1, "Algoritma / Yapı", 122);
    lv_sutun_ekle(st->t4_perf_liste, 2, "Süre", 68);
    lv_sutun_ekle(st->t4_perf_liste, 3, "Karşılaştırma", 82);
    lv_sutun_ekle(st->t4_perf_liste, 4, "Taşıma", 72);
    lv_sutun_ekle(st->t4_perf_liste, 5, "Notlar", 120);

    /* Tab 5 */
    st->t5_sol_kutu = kontrol_olustur(p, L"STATIC", "  IRaporlanabilir Arayüzü İnceleyicisi (OOP Interface)", lbl_st, 0, 0, st->font_kart_baslik);
    st->t5_takip_lbl = kontrol_olustur(p, L"STATIC", "Takip No:", lbl_st, 0, 0, st->font_normal);
    st->t5_takip = kontrol_olustur(p, L"EDIT", "TRK10001", edt_st, 0, ID_T5_TAKIP, st->font_normal);
    edit_enter_bagla(st->t5_takip);
    st->t5_btn_kargo_rapor = kontrol_olustur(p, L"BUTTON", "Kargo Raporla", BS_OWNERDRAW, 0, ID_T5_BTN_KARGO_RAPOR, st->font_kalin);
    st->t5_btn_graf_rapor = kontrol_olustur(p, L"BUTTON", "Graf Raporla", BS_OWNERDRAW, 0, ID_T5_BTN_GRAF_RAPOR, st->font_kalin);
    st->t5_rapor_cikti = kontrol_olustur(p, L"EDIT", "", ro_st, 0, ID_T5_RAPOR_CIKTI, st->font_mono);
    st->t5_sistem_panel = tuval_olustur(st, ID_T5_SISTEM_PANEL);
}

/* --- Ana Pencere Mesaj Dongusu --- */

static LRESULT CALLBACK ana_pencere_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    GuiDurum *st = (GuiDurum *)(UINT_PTR)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (msg) {
        case WM_NCCREATE: {
            CREATESTRUCTW *cs = (CREATESTRUCTW *)lParam;
            st = (GuiDurum *)cs->lpCreateParams;
            st->ana_pencere = hwnd;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)(UINT_PTR)st);
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        }

        case WM_CREATE:
            kontrolleri_olustur(st);
            gui_yerlesim_hesapla(st);
            tum_verileri_tazele(st);
            t4_perf_csv_yukle(st);
            aksiyon_irapor_yaz(st, 0);
            gui_sekme_degistir(st, 0);
            if (st->sys->rota_dosya_eksik || st->sys->kargo_dosya_eksik) {
                durum_guncelle(st, "[UYARI] CSV veri dosyası bulunamadı! Program çökmeden boş yapılarla devam ediyor.");
            } else {
                durum_guncelle(st, "[HAZIR] Final v1.0 Win32 GUI açıldı. Tüm veri yapıları senkronize.");
            }
            return 0;

        case WM_GETMINMAXINFO: {
            MINMAXINFO *mmi = (MINMAXINFO *)lParam;
            mmi->ptMinTrackSize.x = 1024;
            mmi->ptMinTrackSize.y = 620;
            return 0;
        }

        case WM_SIZE:
            if (st != NULL) {
                gui_yerlesim_hesapla(st);
                InvalidateRect(hwnd, NULL, TRUE);
            }
            return 0;

        case WM_DRAWITEM:
            if (st != NULL) {
                owner_draw_ciz(st, (const DRAWITEMSTRUCT *)lParam);
                return TRUE;
            }
            break;

        case WM_CTLCOLORSTATIC: {
            HWND ctrl = (HWND)lParam;
            HDC hdc = (HDC)wParam;
            if (st == NULL) break;
            if (ctrl == st->alt_durum) {
                SetTextColor(hdc, RENK_METIN_KOYU);
                SetBkColor(hdc, RENK_STATUS_BG);
                return (LRESULT)st->firca_status;
            }
            if (ctrl == st->t0_bilgi || ctrl == st->t3_onek_lbl) {
                SetTextColor(hdc, RENK_METIN_KOYU);
                SetBkColor(hdc, RENK_ARKA_PLAN);
                return (LRESULT)st->firca_arka;
            }
            SetTextColor(hdc, RENK_METIN_KOYU);
            SetBkColor(hdc, RENK_KART_BG);
            return (LRESULT)st->firca_beyaz;
        }

        case WM_PAINT:
            if (st != NULL) {
                PAINTSTRUCT ps;
                HDC hdc = BeginPaint(hwnd, &ps);
                RECT rc, sb, hdr, hdr_alt, brand, brand_alt, foot, st_bar;
                int w, h;

                GetClientRect(hwnd, &rc);
                w = rc.right - rc.left;
                h = rc.bottom - rc.top;

                FillRect(hdc, &rc, st->firca_arka);

                /* Sol Sidebar */
                sb.left = 0; sb.top = 0; sb.right = 228; sb.bottom = h;
                FillRect(hdc, &sb, st->firca_sidebar);

                brand.left = 0; brand.top = 0; brand.right = 228; brand.bottom = 82;
                {
                    HBRUSH br = CreateSolidBrush(RENK_BORDO);
                    FillRect(hdc, &brand, br);
                    DeleteObject(br);
                }
                brand_alt.left = 0; brand_alt.top = 82; brand_alt.right = 228; brand_alt.bottom = 85;
                {
                    HBRUSH br = CreateSolidBrush(RGB(185, 28, 28));
                    FillRect(hdc, &brand_alt, br);
                    DeleteObject(br);
                }
                {
                    RECT t1 = { 16, 14, 212, 46 };
                    RECT t2 = { 16, 46, 212, 70 };
                    gui_metin_yaz_utf8(hdc, t1, "KARGO & ROTA", DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                                       RGB(255, 255, 255), st->font_baslik);
                    gui_metin_yaz_utf8(hdc, t2, "BLG203 Veri Yapıları v1.0",
                                       DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                                       RGB(254, 202, 202), st->font_kucuk);
                }

                foot.left = 14; foot.top = h - 78; foot.right = 214; foot.bottom = h - 14;
                gui_yuvarlak_kutu_ciz(hdc, foot, RGB(30, 41, 59), RGB(51, 65, 85), 8);
                {
                    RECT f1 = { foot.left + 10, foot.top + 8, foot.right - 10, foot.top + 28 };
                    RECT f2 = { foot.left + 10, foot.top + 27, foot.right - 10, foot.top + 45 };
                    RECT f3 = { foot.left + 10, foot.top + 44, foot.right - 10, foot.top + 60 };
                    gui_metin_yaz_utf8(hdc, f1, "Sudem Kavuzkoz", DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                                       RGB(255, 255, 255), st->font_kalin);
                    gui_metin_yaz_utf8(hdc, f2, "No: 241201023 (BM)", DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                                       RGB(148, 163, 184), st->font_kucuk);
                    gui_metin_yaz_utf8(hdc, f3, "ISO C99 | 0 Sızıntı", DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                                       RGB(52, 211, 153), st->font_kucuk);
                }

                /* Ust Baslik Cubugu */
                hdr.left = 228; hdr.top = 0; hdr.right = w; hdr.bottom = 64;
                FillRect(hdc, &hdr, st->firca_beyaz);
                hdr_alt.left = 228; hdr_alt.top = 63; hdr_alt.right = w; hdr_alt.bottom = 64;
                {
                    HBRUSH br = CreateSolidBrush(RENK_KENARLIK);
                    FillRect(hdc, &hdr_alt, br);
                    DeleteObject(br);
                }
                {
                    RECT hb = { 246, 8, w - 250, 36 };
                    RECT ha = { 246, 36, w - 250, 56 };
                    gui_metin_yaz_utf8(hdc, hb, SEKME_BASLIKLARI[st->aktif_sekme],
                                       DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                                       RENK_METIN_KOYU, st->font_baslik);
                    gui_metin_yaz_utf8(hdc, ha, SEKME_ACIKLAMALARI[st->aktif_sekme],
                                       DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                                       RENK_METIN_GRI, st->font_kucuk);
                }

                /* Aktif Sekme Kart Kenarliklari (Beyaz Arka Plan) */
                {
                    int cx = 246, cy = 80, cw = w - 264, ch = h - 122;
                    if (st->aktif_sekme == 1) {
                        int sw = (cw - 18) / 2;
                        RECT r1 = { cx, cy, cx + sw, cy + ch };
                        RECT r2 = { cx + sw + 18, cy, cx + cw, cy + ch };
                        gui_yuvarlak_kutu_ciz(hdc, r1, RENK_KART_BG, RENK_KENARLIK, 10);
                        gui_yuvarlak_kutu_ciz(hdc, r2, RENK_KART_BG, RENK_KENARLIK, 10);
                    } else if (st->aktif_sekme == 2) {
                        int mw = (cw * 65) / 100;
                        RECT r2 = { cx + mw + 16, cy, cx + cw, cy + ch };
                        gui_yuvarlak_kutu_ciz(hdc, r2, RENK_KART_BG, RENK_KENARLIK, 10);
                    } else if (st->aktif_sekme == 4) {
                        int ust_h = (cw >= 950) ? 128 : 162;
                        RECT r1 = { cx, cy, cx + cw, cy + ust_h };
                        gui_yuvarlak_kutu_ciz(hdc, r1, RENK_KART_BG, RENK_KENARLIK, 10);
                    } else if (st->aktif_sekme == 5) {
                        int sw = (cw - 18) / 2;
                        RECT r1 = { cx, cy, cx + sw, cy + ch };
                        gui_yuvarlak_kutu_ciz(hdc, r1, RENK_KART_BG, RENK_KENARLIK, 10);
                    }
                }

                /* Alt Durum Cubugu */
                st_bar.left = 228; st_bar.top = h - 28; st_bar.right = w; st_bar.bottom = h;
                FillRect(hdc, &st_bar, st->firca_status);

                EndPaint(hwnd, &ps);
                return 0;
            }
            break;

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);
            if (st == NULL) break;

            if (id >= ID_NAV_BASE && id < ID_NAV_BASE + GUI_SEKME_SAYISI) {
                gui_sekme_degistir(st, id - ID_NAV_BASE);
                return 0;
            }
            if (id == ID_HDR_YENILE) {
                tum_verileri_tazele(st);
                durum_guncelle(st, "[YENİLENDİ] Tüm ekranlar güncel veri yapılarıyla senkronize edildi.");
                return 0;
            }
            if (id == ID_HDR_KAYDET) {
                aksiyon_csv_kaydet(st, 1);
                return 0;
            }
            if (id == ID_T0_BTN_ARA || (id == ID_T0_ARAMA_MOD && code == CBN_SELCHANGE)) {
                int mod = (int)SendMessageW(st->t0_arama_mod, CB_GETCURSEL, 0, 0);
                char q[64];
                wnd_metin_al(st->t0_arama_kutu, q, sizeof(q));
                t0_listeyi_guncelle(st, mod, q);
                return 0;
            }
            if (id == ID_T0_BTN_SIFIRLA) {
                SendMessageW(st->t0_arama_mod, CB_SETCURSEL, 5, 0);
                wnd_metin_ayarla(st->t0_arama_kutu, "");
                t0_listeyi_guncelle(st, 5, "");
                return 0;
            }
            if (id == ID_T0_BTN_GERI_AL || id == ID_T1_BTN_UNDO) {
                aksiyon_geri_al(st);
                return 0;
            }
            if (id == ID_T0_BTN_SIL) {
                aksiyon_kargo_sil(st);
                return 0;
            }
            if (id == ID_T0_BTN_ROTA) {
                int sec = (int)SendMessageW(st->t0_liste, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
                wchar_t wtakip[32];
                char takip[32];
                Kargo *k;
                if (sec < 0) {
                    durum_guncelle(st, "[UYARI] Rotasını çizmek için listeden bir kargo seçin.");
                    return 0;
                }
                {
                    LVITEMW lvi;
                    ZeroMemory(&lvi, sizeof(lvi));
                    lvi.pszText = wtakip;
                    lvi.cchTextMax = 32;
                    SendMessageW(st->t0_liste, LVM_GETITEMTEXTW, (WPARAM)sec, (LPARAM)&lvi);
                    gui_wide_to_utf8(wtakip, takip, sizeof(takip));
                }
                k = hash_ara(st->sys->hash_tablosu, takip);
                if (k != NULL) {
                    aksiyon_dijkstra_calistir(st, k->kaynak_sehir, k->hedef_sehir);
                    gui_sekme_degistir(st, 2);
                }
                return 0;
            }
            if (id == ID_T1_TIP && code == CBN_SELCHANGE) {
                t1_tip_etiketleri_guncelle(st);
                return 0;
            }
            if (id == ID_T1_BTN_EKLE) {
                aksiyon_kargo_ekle(st);
                return 0;
            }
            if (id == ID_T1_BTN_CIKAR) {
                aksiyon_en_oncelikli_cikar(st);
                return 0;
            }
            if (id == ID_T1_BTN_TESLIM) {
                aksiyon_teslim_et(st);
                return 0;
            }
            if (id == ID_T2_BTN_DIJKSTRA) {
                aksiyon_dijkstra_calistir(st, NULL, NULL);
                return 0;
            }
            if (id == ID_T2_BTN_KRUSKAL) {
                aksiyon_mst_calistir(st, 0);
                return 0;
            }
            if (id == ID_T2_BTN_PRIM) {
                aksiyon_mst_calistir(st, 1);
                return 0;
            }
            if (id == ID_T2_BTN_BFS) {
                aksiyon_dolasim_calistir(st, 0);
                return 0;
            }
            if (id == ID_T2_BTN_DFS) {
                aksiyon_dolasim_calistir(st, 1);
                return 0;
            }
            if (id == ID_T2_BTN_SEHIR_EKLE) { aksiyon_graf_duzenle(st, 0); return 0; }
            if (id == ID_T2_BTN_ROTA_EKLE) { aksiyon_graf_duzenle(st, 1); return 0; }
            if (id == ID_T2_BTN_ROTA_SIL) { aksiyon_graf_duzenle(st, 2); return 0; }

            if ((id >= ID_T3_BTN_HEAP && id <= ID_T3_BTN_HASH) || id == ID_T3_BTN_BST) {
                int eski = st->gorsel_mod;
                int yeni = (id == ID_T3_BTN_BST) ? 4 : (id - ID_T3_BTN_HEAP);
                st->gorsel_mod = yeni;
                t3_trie_mod_senkronize(st, eski, yeni);
                InvalidateRect(st->t3_btn_heap, NULL, FALSE);
                InvalidateRect(st->t3_btn_alici_trie, NULL, FALSE);
                InvalidateRect(st->t3_btn_sehir_trie, NULL, FALSE);
                InvalidateRect(st->t3_btn_hash, NULL, FALSE);
                InvalidateRect(st->t3_btn_bst, NULL, FALSE);
                InvalidateRect(st->t3_canvas, NULL, FALSE);
                return 0;
            }
            if (id == ID_T3_BTN_VURGULA) {
                wnd_metin_al(st->t3_onek_kutu, st->trie_vurgulanan_onek, sizeof(st->trie_vurgulanan_onek));
                if (st->gorsel_mod == 2) {
                    guvenli_strncpy(st->trie_sehir_onek, st->trie_vurgulanan_onek, sizeof(st->trie_sehir_onek));
                    wnd_metin_ayarla(st->t3_onek_lbl, "Şehir Öneki:");
                } else {
                    st->gorsel_mod = 1;
                    guvenli_strncpy(st->trie_alici_onek, st->trie_vurgulanan_onek, sizeof(st->trie_alici_onek));
                    wnd_metin_ayarla(st->t3_onek_lbl, "Alıcı Öneki:");
                }
                InvalidateRect(st->t3_btn_heap, NULL, FALSE);
                InvalidateRect(st->t3_btn_alici_trie, NULL, FALSE);
                InvalidateRect(st->t3_btn_sehir_trie, NULL, FALSE);
                InvalidateRect(st->t3_btn_hash, NULL, FALSE);
                InvalidateRect(st->t3_btn_bst, NULL, FALSE);
                InvalidateRect(st->t3_canvas, NULL, FALSE);
                return 0;
            }
            if (id == ID_T4_BTN_SIRALA) {
                aksiyon_liste_sirala(st);
                return 0;
            }
            if (id == ID_T4_BTN_CSV_YUKLE) {
                t4_perf_csv_yukle(st);
                durum_guncelle(st, "[YÜKLENDİ] performans_sonuclari.csv ölçümleri grafik ve tabloya yüklendi.");
                return 0;
            }
            if (id == ID_T4_BTN_DENEY) {
                int ans = MessageBoxW(hwnd,
                                      L"1.000, 10.000 ve 100.000 kayıt üzerinde canlı deney çalıştırılsın mı?\n(~8-10 saniye sürebilir.)",
                                      L"Canlı Performans Deneyi", MB_YESNO | MB_ICONQUESTION);
                if (ans == IDYES) {
                    char yol[256];
                    HCURSOR old_cur = SetCursor(LoadCursorW(NULL, MAKEINTRESOURCEW(32514)));
                    perf_csv_yolu_coz(st, yol, sizeof(yol));
                    performans_deneyi_calistir(yol, 0);
                    t4_perf_csv_yukle(st);
                    SetCursor(old_cur);
                    durum_guncelle(st, "[TAMAMLANDI] 1k / 10k / 100k deneysel ölçümleri güncellendi.");
                }
                return 0;
            }
            if (id == ID_T5_BTN_KARGO_RAPOR) {
                aksiyon_irapor_yaz(st, 0);
                return 0;
            }
            if (id == ID_T5_BTN_GRAF_RAPOR) {
                aksiyon_irapor_yaz(st, 1);
                return 0;
            }
            break;
        }

        case WM_CLOSE:
            if (st != NULL) {
                aksiyon_csv_kaydet(st, 0);
            }
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        default:
            break;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static HFONT font_yap(int yukseklik, int kalinlik, const wchar_t *ad) {
    return CreateFontW(yukseklik, 0, 0, 0, kalinlik, FALSE, FALSE, FALSE,
                       TURKISH_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, ad);
}

int gui_baslat(KargoSistemi *sys) {
    GuiDurum *st;
    INITCOMMONCONTROLSEX icex;
    WNDCLASSEXW wc_ana, wc_tuval;
    MSG msg;

    if (sys == NULL) {
        return 1;
    }

    SetProcessDPIAware();

    icex.dwSize = sizeof(icex);
    icex.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    st = (GuiDurum *)calloc(1, sizeof(GuiDurum));
    if (st == NULL) {
        return 1;
    }
    st->sys = sys;
    st->hover_nav = -1;
    guvenli_strncpy(st->trie_alici_onek, "Ayşe", sizeof(st->trie_alici_onek));
    guvenli_strncpy(st->trie_sehir_onek, "An", sizeof(st->trie_sehir_onek));
    guvenli_strncpy(st->trie_vurgulanan_onek, st->trie_alici_onek, sizeof(st->trie_vurgulanan_onek));

    st->font_baslik = font_yap(-21, FW_BOLD, L"Segoe UI");
    st->font_altbaslik = font_yap(-14, FW_SEMIBOLD, L"Segoe UI");
    st->font_kart_baslik = font_yap(-16, FW_BOLD, L"Segoe UI");
    st->font_normal = font_yap(-14, FW_NORMAL, L"Segoe UI");
    st->font_kalin = font_yap(-14, FW_SEMIBOLD, L"Segoe UI");
    st->font_kucuk = font_yap(-12, FW_NORMAL, L"Segoe UI");
    st->font_mono = font_yap(-13, FW_NORMAL, L"Consolas");

    st->firca_arka = CreateSolidBrush(RENK_ARKA_PLAN);
    st->firca_beyaz = CreateSolidBrush(RENK_KART_BG);
    st->firca_sidebar = CreateSolidBrush(RENK_SIDEBAR_BG);
    st->firca_status = CreateSolidBrush(RENK_STATUS_BG);

    ZeroMemory(&wc_ana, sizeof(wc_ana));
    wc_ana.cbSize = sizeof(wc_ana);
    wc_ana.lpfnWndProc = ana_pencere_proc;
    wc_ana.hInstance = GetModuleHandleW(NULL);
    wc_ana.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc_ana.hIcon = LoadIconW(NULL, MAKEINTRESOURCEW(32512));
    wc_ana.hbrBackground = st->firca_arka;
    wc_ana.lpszClassName = SINIF_ANA;
    RegisterClassExW(&wc_ana);

    ZeroMemory(&wc_tuval, sizeof(wc_tuval));
    wc_tuval.cbSize = sizeof(wc_tuval);
    wc_tuval.lpfnWndProc = tuval_proc;
    wc_tuval.hInstance = GetModuleHandleW(NULL);
    wc_tuval.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc_tuval.lpszClassName = SINIF_TUVAL;
    RegisterClassExW(&wc_tuval);

    {
        int scr_w = GetSystemMetrics(SM_CXSCREEN);
        int scr_h = GetSystemMetrics(SM_CYSCREEN);
        int win_w = (scr_w > 1380) ? 1320 : (scr_w - 40);
        int win_h = (scr_h > 840) ? 790 : (scr_h - 40);
        int wx = (scr_w - win_w) / 2;
        int wy = (scr_h - win_h) / 2;
        if (wx < 20) wx = 20;
        if (wy < 20) wy = 20;

        st->ana_pencere = CreateWindowExW(
            0, SINIF_ANA,
            L"BLG203 Kargo Dağıtım ve Rota Optimizasyon Sistemi (Final v1.0 - Win32 GUI)",
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            wx, wy, win_w, win_h,
            NULL, NULL, GetModuleHandleW(NULL), st);
    }

    if (st->ana_pencere != NULL) {
        ShowWindow(st->ana_pencere, SW_SHOW);
        UpdateWindow(st->ana_pencere);

        if (sys->rota_dosya_eksik || sys->kargo_dosya_eksik) {
            MessageBoxW(
                st->ana_pencere,
                L"Açılış CSV veri dosyalarından biri veya ikisi bulunamadı (veri/rotalar.csv, veri/kargolar.csv).\n\n"
                L"Program çökmeden boş dağıtım ağı / boş kargo listesi ile devam ediyor; yeni kayıt ekleyip çıkışta kaydedebilirsiniz.",
                L"BLG203 Veri Dosyası Uyarısı",
                MB_OK | MB_ICONWARNING);
        }

        while (GetMessageW(&msg, NULL, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (st->aktif_rota_var) {
        graf_rota_sonucu_temizle(&st->aktif_rota);
    }
    if (st->aktif_mst_var) {
        graf_mst_sonucu_temizle(&st->aktif_mst);
    }
    if (st->aktif_dolasim_var) {
        graf_dolasim_temizle(&st->aktif_dolasim);
    }

    DeleteObject(st->font_baslik);
    DeleteObject(st->font_altbaslik);
    DeleteObject(st->font_kart_baslik);
    DeleteObject(st->font_normal);
    DeleteObject(st->font_kalin);
    DeleteObject(st->font_kucuk);
    DeleteObject(st->font_mono);
    DeleteObject(st->firca_arka);
    DeleteObject(st->firca_beyaz);
    DeleteObject(st->firca_sidebar);
    DeleteObject(st->firca_status);
    free(st);

    return 0;
}
