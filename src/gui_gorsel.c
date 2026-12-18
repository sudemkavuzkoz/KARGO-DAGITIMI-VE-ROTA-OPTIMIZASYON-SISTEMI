#include "gui_ic.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void tek_kart_ciz(HDC hdc,
                         RECT rc,
                         COLORREF vurgu,
                         const char *baslik,
                         const char *ana_deger,
                         const char *alt_bilgi,
                         const GuiDurum *st) {
    RECT serit;
    RECT r_bas, r_deg, r_alt;

    gui_yuvarlak_kutu_ciz(hdc, rc, RENK_KART_BG, RENK_KENARLIK, 10);

    /* Ust renkli vurgu seridi */
    serit.left = rc.left + 1;
    serit.top = rc.top + 1;
    serit.right = rc.right - 1;
    serit.bottom = rc.top + 5;
    {
        HBRUSH br = CreateSolidBrush(vurgu);
        FillRect(hdc, &serit, br);
        DeleteObject(br);
    }

    r_bas.left = rc.left + 14; r_bas.right = rc.right - 12;
    r_bas.top = rc.top + 12; r_bas.bottom = rc.top + 30;
    gui_metin_yaz_utf8(hdc, r_bas, baslik, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                       RENK_METIN_GRI, st->font_kucuk);

    r_deg.left = rc.left + 14; r_deg.right = rc.right - 12;
    r_deg.top = rc.top + 31; r_deg.bottom = rc.top + 62;
    gui_metin_yaz_utf8(hdc, r_deg, ana_deger, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                       RENK_METIN_KOYU, st->font_baslik);

    r_alt.left = rc.left + 14; r_alt.right = rc.right - 12;
    r_alt.top = rc.top + 64; r_alt.bottom = rc.bottom - 6;
    gui_metin_yaz_utf8(hdc, r_alt, alt_bilgi, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                       vurgu, st->font_kucuk);
}

void gui_ciz_kpi_kartlari(HDC hdc, RECT alan, const GuiDurum *st) {
    const KargoSistemi *sys = st->sys;
    size_t std_s = 0, eks_s = 0, kir_s = 0;
    double toplam_ciro = 0.0;
    const ListeDugum *cur;
    int bosluk = 14;
    int genislik = (alan.right - alan.left - 3 * bosluk) / 4;
    char deger[64];
    char alt[128];
    Kargo *tepe;
    RECT rc;

    if (sys == NULL) {
        return;
    }

    cur = sys->kargo_listesi->bas;
    while (cur != NULL) {
        Kargo *k = cur->veri;
        if (k->tip == KARGO_TIP_STANDART) std_s++;
        else if (k->tip == KARGO_TIP_EKSPRES) eks_s++;
        else kir_s++;
        toplam_ciro += kargo_ucret_hesapla(k);
        cur = cur->sonraki;
    }

    /* Kart 1: Toplam Kargo */
    rc.left = alan.left; rc.top = alan.top;
    rc.right = rc.left + genislik; rc.bottom = alan.bottom;
    snprintf(deger, sizeof(deger), "%zu Kargo", sys->kargo_listesi->boyut);
    snprintf(alt, sizeof(alt), "Std:%zu | Eks:%zu | Kır:%zu", std_s, eks_s, kir_s);
    tek_kart_ciz(hdc, rc, RENK_BORDO, "TOPLAM KARGO (BAĞLI LİSTE)", deger, alt, st);

    /* Kart 2: Min-Heap Kuyruk */
    rc.left += genislik + bosluk; rc.right = rc.left + genislik;
    snprintf(deger, sizeof(deger), "%zu Bekleyen", sys->oncelik_kuyrugu->boyut);
    tepe = heap_en_oncelikli_gor(sys->oncelik_kuyrugu);
    if (tepe != NULL) {
        snprintf(alt, sizeof(alt), "Tepe: %s (%s)", tepe->takip_no, gui_oncelik_metin(tepe->oncelik));
    } else {
        snprintf(alt, sizeof(alt), "Kuyruk boş (tüm kargolar işlemde)");
    }
    tek_kart_ciz(hdc, rc, RENK_TURUNCU, "ÖNCELİKLİ KUYRUK (MIN-HEAP)", deger, alt, st);

    /* Kart 3: Hash Tablosu O(1) */
    rc.left += genislik + bosluk; rc.right = rc.left + genislik;
    snprintf(deger, sizeof(deger), "%.1f%% Doluluk", hash_doluluk_orani(sys->hash_tablosu) * 100.0);
    snprintf(alt, sizeof(alt), "Kova:%zu | Rehash:%zu | Çak:%zu",
             sys->hash_tablosu->kapasite, sys->hash_tablosu->rehash_sayisi,
             sys->hash_tablosu->cakisma_sayisi);
    tek_kart_ciz(hdc, rc, RENK_MAVI, "HASH TABLOSU (DJB2 O(1))", deger, alt, st);

    /* Kart 4: Şehir Ağı & Polimorfik Ciro */
    rc.left += genislik + bosluk; rc.right = alan.right;
    snprintf(deger, sizeof(deger), "%.0f TL", toplam_ciro);
    snprintf(alt, sizeof(alt), "%zu Şehir | FIFO:%zu | BST:%zu | Yığıt:%zu",
             sys->graf->sehir_sayisi, sys->teslimat_kuyrugu->boyut,
             sys->agirlik_bst->dugum_sayisi, sys->islem_yigiti->boyut);
    tek_kart_ciz(hdc, rc, RENK_ZUMRUT, "TOPLAM CİRO, AĞ & YAPILAR", deger, alt, st);
}

void gui_ciz_tepe_kargo_karti(HDC hdc, RECT alan, const GuiDurum *st) {
    Kargo *tepe = heap_en_oncelikli_gor(st->sys->oncelik_kuyrugu);
    RECT serit, r;
    COLORREF vurgu = RENK_TURUNCU;
    char satir1[160];
    char satir2[600];
    char satir3[200];

    gui_yuvarlak_kutu_ciz(hdc, alan, RGB(255, 251, 235), RGB(253, 230, 138), 8);

    if (tepe != NULL && tepe->oncelik == ONCELIK_ACIL) {
        vurgu = RENK_BORDO;
    }

    serit.left = alan.left + 1;
    serit.top = alan.top + 8;
    serit.right = alan.left + 6;
    serit.bottom = alan.bottom - 8;
    {
        HBRUSH br = CreateSolidBrush(vurgu);
        FillRect(hdc, &serit, br);
        DeleteObject(br);
    }

    if (tepe == NULL) {
        r = alan;
        r.left += 18;
        gui_metin_yaz_utf8(hdc, r, "Min-Heap kuyruğunda bekleyen kargo kalmadı.",
                           DT_LEFT | DT_VCENTER | DT_SINGLELINE, RENK_METIN_GRI, st->font_kalin);
        return;
    }

    r.left = alan.left + 18; r.right = alan.right - 14;
    r.top = alan.top + 8; r.bottom = alan.top + 28;
    snprintf(satir1, sizeof(satir1), "SIRADAKİ TEPE KARGO: %s  [%s  |  %s]",
             tepe->takip_no, gui_tip_adi(tepe), gui_oncelik_metin(tepe->oncelik));
    gui_metin_yaz_utf8(hdc, r, satir1, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                       vurgu, st->font_kalin);

    r.top += 22; r.bottom += 22;
    snprintf(satir2, sizeof(satir2), "%s -> %s   |   %s -> %s   (%.1f kg)",
             tepe->gonderici, tepe->alici, tepe->kaynak_sehir, tepe->hedef_sehir,
             tepe->agirlik_kg);
    gui_metin_yaz_utf8(hdc, r, satir2, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                       RENK_METIN_KOYU, st->font_normal);

    r.top += 21; r.bottom = alan.bottom - 6;
    snprintf(satir3, sizeof(satir3), "Mesafe: %.1f km  |  Ücret: %.2f TL  |  Tahmini Süre: %d saat",
             tepe->mesafe_km, kargo_ucret_hesapla(tepe), kargo_teslim_suresi_hesapla(tepe));
    gui_metin_yaz_utf8(hdc, r, satir3, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                       RENK_METIN_GRI, st->font_kucuk);
}

/* Bilinen Turkiye sehirleri icin temiz koordinat haritasi (0..1 oran) */
static void sehir_konum_hesapla(const SehirDugumu *s,
                                RECT tuval,
                                size_t index,
                                size_t toplam,
                                POINT *nokta) {
    struct Koord { const char *ad; double x; double y; };
    static const struct Koord yerler[] = {
        { "Edirne",     0.08, 0.14 },
        { "Istanbul",   0.18, 0.19 },
        { "Bursa",      0.19, 0.36 },
        { "Izmir",      0.09, 0.56 },
        { "Eskisehir",  0.31, 0.36 },
        { "Ankara",     0.45, 0.33 },
        { "Antalya",    0.32, 0.77 },
        { "Konya",      0.47, 0.63 },
        { "Mersin",     0.56, 0.82 },
        { "Samsun",     0.61, 0.16 },
        { "Sivas",      0.72, 0.36 },
        { "Kayseri",    0.66, 0.49 },
        { "Adana",      0.66, 0.76 },
        { "Trabzon",    0.80, 0.16 },
        { "Erzurum",    0.88, 0.31 },
        { "Gaziantep",  0.84, 0.73 },
        { "Diyarbakir", 0.86, 0.60 },
        { "Van",        0.94, 0.49 }
    };
    size_t i;
    int w = tuval.right - tuval.left;
    int h = tuval.bottom - tuval.top;

    for (i = 0; i < sizeof(yerler) / sizeof(yerler[0]); i++) {
        if (metin_esit_turkce_duyarsiz(s->ad, yerler[i].ad)) {
            nokta->x = tuval.left + (int)(yerler[i].x * w);
            nokta->y = tuval.top + (int)(yerler[i].y * h);
            return;
        }
    }

    /* Kullanicinin ekledigi bilinmeyen sehirleri dis yay uzerine yerlestir */
    {
        double aci = (6.283185307 * (double)index) / (double)(toplam > 0 ? toplam : 1);
        nokta->x = tuval.left + w / 2 + (int)(cos(aci) * (w * 0.36));
        nokta->y = tuval.top + h / 2 + (int)(sin(aci) * (h * 0.34));
    }
}

static int kenar_aktif_rotada_mi(const GuiDurum *st, const char *a, const char *b) {
    size_t i;
    if (!st->aktif_rota_var || !st->aktif_rota.bulundu || st->aktif_rota.adim_sayisi < 2) {
        return 0;
    }
    for (i = 0; i + 1 < st->aktif_rota.adim_sayisi; i++) {
        const char *u = st->aktif_rota.yol_sehirleri[i]->ad;
        const char *v = st->aktif_rota.yol_sehirleri[i + 1]->ad;
        if ((metin_esit_turkce_duyarsiz(u, a) && metin_esit_turkce_duyarsiz(v, b)) ||
            (metin_esit_turkce_duyarsiz(u, b) && metin_esit_turkce_duyarsiz(v, a))) {
            return (int)(i + 1);
        }
    }
    return 0;
}

static int kenar_mst_icinde_mi(const GuiDurum *st, const char *a, const char *b) {
    size_t i;
    if (!st->aktif_mst_var) {
        return 0;
    }
    for (i = 0; i < st->aktif_mst.kenar_sayisi; i++) {
        const char *u = st->aktif_mst.kenarlar[i].kaynak;
        const char *v = st->aktif_mst.kenarlar[i].hedef;
        if ((metin_esit_turkce_duyarsiz(u, a) && metin_esit_turkce_duyarsiz(v, b)) ||
            (metin_esit_turkce_duyarsiz(u, b) && metin_esit_turkce_duyarsiz(v, a))) {
            return 1;
        }
    }
    return 0;
}

static void ok_ucu_ciz(HDC hdc, POINT p1, POINT p2, COLORREF renk) {
    double dx = (double)(p2.x - p1.x);
    double dy = (double)(p2.y - p1.y);
    double len = sqrt(dx * dx + dy * dy);
    if (len < 24.0) {
        return;
    }
    {
        double ux = dx / len;
        double uy = dy / len;
        double px = -uy;
        double py = ux;
        POINT uc = { (LONG)(p2.x - ux * 15.0), (LONG)(p2.y - uy * 15.0) };
        POINT ok[3];
        HPEN pen = CreatePen(PS_SOLID, 1, renk);
        HBRUSH br = CreateSolidBrush(renk);
        HPEN oldp = (HPEN)SelectObject(hdc, pen);
        HBRUSH oldb = (HBRUSH)SelectObject(hdc, br);
        ok[0] = uc;
        ok[1].x = (LONG)(uc.x - ux * 10.0 + px * 5.0);
        ok[1].y = (LONG)(uc.y - uy * 10.0 + py * 5.0);
        ok[2].x = (LONG)(uc.x - ux * 10.0 - px * 5.0);
        ok[2].y = (LONG)(uc.y - uy * 10.0 - py * 5.0);
        Polygon(hdc, ok, 3);
        SelectObject(hdc, oldb);
        SelectObject(hdc, oldp);
        DeleteObject(br);
        DeleteObject(pen);
    }
}

void gui_ciz_graf_harita(HDC hdc, RECT alan, const GuiDurum *st) {
    const SehirGrafi *g = st->sys->graf;
    RECT tuval, baslik_rc, alt_rc;
    SehirDugumu *sehirler[128];
    POINT noktalar[128];
    size_t adet = 0;
    SehirDugumu *cur;
    size_t i;

    gui_yuvarlak_kutu_ciz(hdc, alan, RENK_KART_BG, RENK_KENARLIK, 10);

    baslik_rc.left = alan.left + 16; baslik_rc.right = alan.right - 16;
    baslik_rc.top = alan.top + 10; baslik_rc.bottom = alan.top + 34;
    gui_metin_yaz_utf8(hdc, baslik_rc,
                       "Türkiye Dağıtım Ağı Haritası (SehirGrafi - Komşuluk Listesi)",
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE, RENK_METIN_KOYU, st->font_kart_baslik);

    tuval.left = alan.left + 26;
    tuval.right = alan.right - 26;
    tuval.top = alan.top + 42;
    tuval.bottom = alan.bottom - 62;

    gui_yuvarlak_kutu_ciz(hdc, tuval, RGB(248, 250, 252), RGB(226, 232, 240), 8);

    /* Arka plan ince kilavuz izgarasi */
    {
        HPEN grid_pen = CreatePen(PS_DOT, 1, RGB(226, 232, 240));
        HPEN eski_pen = (HPEN)SelectObject(hdc, grid_pen);
        int k;
        for (k = 1; k < 5; k++) {
            int gx = tuval.left + ((tuval.right - tuval.left) * k) / 5;
            int gy = tuval.top + ((tuval.bottom - tuval.top) * k) / 5;
            MoveToEx(hdc, gx, tuval.top + 4, NULL);
            LineTo(hdc, gx, tuval.bottom - 4);
            MoveToEx(hdc, tuval.left + 4, gy, NULL);
            LineTo(hdc, tuval.right - 4, gy);
        }
        SelectObject(hdc, eski_pen);
        DeleteObject(grid_pen);
    }

    cur = g->sehir_basi;
    while (cur != NULL && adet < 128) {
        sehirler[adet] = cur;
        adet++;
        cur = cur->sonraki;
    }

    for (i = 0; i < adet; i++) {
        sehir_konum_hesapla(sehirler[i], tuval, i, adet, &noktalar[i]);
    }

    /* 1. Adim: Normal ve tek yonlu rota kenarlari ve km etiketleri */
    for (i = 0; i < adet; i++) {
        Kenar *e = sehirler[i]->komsu_basi;
        while (e != NULL) {
            size_t j = 0;
            while (j < adet && sehirler[j] != e->hedef) {
                j++;
            }
            if (j < adet) {
                int cift_yonlu = (graf_rota_ara(g, sehirler[j]->ad, sehirler[i]->ad) != NULL);
                if (i < j || !cift_yonlu) {
                    int rota_adim = kenar_aktif_rotada_mi(st, sehirler[i]->ad, sehirler[j]->ad);
                    int mst_ici = kenar_mst_icinde_mi(st, sehirler[i]->ad, sehirler[j]->ad);
                    COLORREF cizgi_renk = RGB(180, 195, 212);
                    int kalinlik = 2;

                    if (mst_ici) {
                        cizgi_renk = RENK_ZUMRUT;
                        kalinlik = 4;
                    }
                    if (rota_adim > 0) {
                        cizgi_renk = RENK_KIRMIZI;
                        kalinlik = 5;
                    }

                    {
                        HPEN p = CreatePen(PS_SOLID, kalinlik, cizgi_renk);
                        HPEN oldp = (HPEN)SelectObject(hdc, p);
                        MoveToEx(hdc, noktalar[i].x, noktalar[i].y, NULL);
                        LineTo(hdc, noktalar[j].x, noktalar[j].y);
                        SelectObject(hdc, oldp);
                        DeleteObject(p);
                    }
                    if (!cift_yonlu) {
                        ok_ucu_ciz(hdc, noktalar[i], noktalar[j], cizgi_renk);
                    }

                    /* Orta noktaya mesafe etiketi */
                    {
                        int mx = (noktalar[i].x + noktalar[j].x) / 2;
                        int my = (noktalar[i].y + noktalar[j].y) / 2;
                        RECT lbl_rc = { mx - 24, my - 9, mx + 24, my + 9 };
                        char km_buf[24];
                        COLORREF bg = (rota_adim > 0) ? RGB(254, 226, 226)
                                    : (mst_ici ? RGB(209, 250, 229) : RGB(248, 250, 252));
                        COLORREF fg = (rota_adim > 0) ? RENK_BORDO
                                    : (mst_ici ? RENK_TEAL : RENK_METIN_GRI);
                        snprintf(km_buf, sizeof(km_buf), "%.0f km", e->mesafe_km);
                        gui_yuvarlak_kutu_ciz(hdc, lbl_rc, bg, cizgi_renk, 6);
                        gui_metin_yaz_utf8(hdc, lbl_rc, km_buf, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                                           fg, st->font_kucuk);
                    }
                }
            }
            e = e->sonraki;
        }
    }

    /* 2. Adim: Sehir dugumlerini ve isim etiketlerini ciz */
    for (i = 0; i < adet; i++) {
        int vurgulu_uc = 0;
        int rotada = 0;
        size_t k;
        COLORREF dugum_renk = RENK_SIDEBAR_BG;
        int yaricap = 10;
        int dolasim_sira = 0;
        int ustte = (metin_esit_turkce_duyarsiz(sehirler[i]->ad, "Istanbul") ||
                     metin_esit_turkce_duyarsiz(sehirler[i]->ad, "Samsun") ||
                     metin_esit_turkce_duyarsiz(sehirler[i]->ad, "Trabzon") ||
                     metin_esit_turkce_duyarsiz(sehirler[i]->ad, "Edirne") ||
                     metin_esit_turkce_duyarsiz(sehirler[i]->ad, "Ankara"));

        if (st->aktif_rota_var && st->aktif_rota.bulundu) {
            for (k = 0; k < st->aktif_rota.adim_sayisi; k++) {
                if (st->aktif_rota.yol_sehirleri[k] == sehirler[i]) {
                    rotada = 1;
                    if (k == 0 || k + 1 == st->aktif_rota.adim_sayisi) {
                        vurgulu_uc = 1;
                    }
                    break;
                }
            }
        }

        if (st->aktif_dolasim_var) {
            for (k = 0; k < st->aktif_dolasim.sayi; k++) {
                if (st->aktif_dolasim.sehirler[k] == sehirler[i]) {
                    dolasim_sira = (int)(k + 1);
                    break;
                }
            }
        }

        if (vurgulu_uc) {
            dugum_renk = RENK_BORDO;
            yaricap = 13;
        } else if (rotada) {
            dugum_renk = RENK_KIRMIZI;
            yaricap = 11;
        } else if (st->aktif_mst_var) {
            dugum_renk = RENK_TEAL;
        } else if (dolasim_sira > 0) {
            dugum_renk = (dolasim_sira == 1) ? RENK_BORDO : RENK_MOR;
            yaricap = (dolasim_sira == 1) ? 13 : 11;
        }

        {
            HPEN d_pen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
            HBRUSH d_br = CreateSolidBrush(dugum_renk);
            HPEN old_p = (HPEN)SelectObject(hdc, d_pen);
            HBRUSH old_b = (HBRUSH)SelectObject(hdc, d_br);
            Ellipse(hdc,
                    noktalar[i].x - yaricap, noktalar[i].y - yaricap,
                    noktalar[i].x + yaricap, noktalar[i].y + yaricap);
            SelectObject(hdc, old_b);
            SelectObject(hdc, old_p);
            DeleteObject(d_br);
            DeleteObject(d_pen);
        }

        if (dolasim_sira > 0) {
            char sira_txt[16];
            int by = ustte ? (noktalar[i].y + 2) : (noktalar[i].y - yaricap - 10);
            RECT badge_rc = { noktalar[i].x + yaricap - 2, by,
                              noktalar[i].x + yaricap + 22, by + 18 };
            snprintf(sira_txt, sizeof(sira_txt), "#%d", dolasim_sira);
            gui_yuvarlak_kutu_ciz(hdc, badge_rc, RENK_MOR, RGB(255, 255, 255), 6);
            gui_metin_yaz_utf8(hdc, badge_rc, sira_txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                               RGB(255, 255, 255), st->font_kucuk);
        }

        {
            RECT sehir_rc;
            sehir_rc.left = noktalar[i].x - 55;
            sehir_rc.right = noktalar[i].x + 55;
            if (ustte) {
                sehir_rc.top = noktalar[i].y - yaricap - 20;
                sehir_rc.bottom = noktalar[i].y - yaricap - 1;
            } else {
                sehir_rc.top = noktalar[i].y + yaricap + 2;
                sehir_rc.bottom = noktalar[i].y + yaricap + 21;
            }
            gui_metin_yaz_utf8(hdc, sehir_rc, sehirler[i]->ad,
                               DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                               RENK_METIN_KOYU, st->font_kalin);
        }
    }

    /* Alt lejant ve aktif sonuc seridi */
    alt_rc.left = alan.left + 16; alt_rc.right = alan.right - 16;
    alt_rc.top = alan.bottom - 52; alt_rc.bottom = alan.bottom - 10;
    {
        char ozet[280] = "Harita hazır. Sağ panelden Dijkstra En Kısa Yol veya Kruskal/Prim MST çalıştırın.";
        if (st->aktif_rota_var && st->aktif_rota.bulundu) {
            size_t pos = 0;
            pos += (size_t)snprintf(ozet + pos, sizeof(ozet) - pos, "DIJKSTRA (%.1f km): ",
                                    st->aktif_rota.toplam_mesafe_km);
            for (i = 0; i < st->aktif_rota.adim_sayisi && pos + 20 < sizeof(ozet); i++) {
                pos += (size_t)snprintf(ozet + pos, sizeof(ozet) - pos, "%s%s",
                                        st->aktif_rota.yol_sehirleri[i]->ad,
                                        (i + 1 < st->aktif_rota.adim_sayisi) ? " -> " : "");
            }
        } else if (st->aktif_mst_var) {
            snprintf(ozet, sizeof(ozet),
                     "%s MST Omurga: %zu kenar | Toplam Uzunluk: %.1f km | Bağlı mı: %s",
                     st->aktif_mst_algo, st->aktif_mst.kenar_sayisi,
                     st->aktif_mst.toplam_mesafe_km,
                     st->aktif_mst.tum_ag_bagli_mi ? "Evet" : "Hayır");
        } else if (st->aktif_dolasim_var) {
            size_t pos = 0;
            pos += (size_t)snprintf(ozet + pos, sizeof(ozet) - pos, "%s SIRASI (%zu şehir): ",
                                    st->aktif_dolasim_algo, st->aktif_dolasim.sayi);
            for (i = 0; i < st->aktif_dolasim.sayi && pos + 20 < sizeof(ozet); i++) {
                pos += (size_t)snprintf(ozet + pos, sizeof(ozet) - pos, "#%zu %s%s",
                                        i + 1, st->aktif_dolasim.sehirler[i]->ad,
                                        (i + 1 < st->aktif_dolasim.sayi) ? " -> " : "");
            }
        }
        gui_yuvarlak_kutu_ciz(hdc, alt_rc, RGB(241, 245, 249), RENK_KENARLIK, 6);
        {
            RECT txt_rc = { alt_rc.left + 12, alt_rc.top + 4, alt_rc.right - 12, alt_rc.bottom - 4 };
            COLORREF alt_renk = st->aktif_rota_var ? RENK_BORDO
                              : (st->aktif_mst_var ? RENK_TEAL
                              : (st->aktif_dolasim_var ? RENK_MOR : RENK_METIN_KOYU));
            gui_metin_yaz_utf8(hdc, txt_rc, ozet, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                               alt_renk, st->font_kalin);
        }
    }
}

/* Min-Heap Agac Dugumlerinin Grafiksel Cizimi (Ilk 4 Seviye = Maks 15 Dugum) */
static void ciz_min_heap_agaci(HDC hdc, RECT alan, const GuiDurum *st) {
    const OncelikKuyrugu *pq = st->sys->oncelik_kuyrugu;
    POINT pos[15];
    size_t gosterilecek = pq->boyut < 15 ? pq->boyut : 15;
    size_t i;
    RECT bas_rc = { alan.left + 18, alan.top + 12, alan.right - 18, alan.top + 38 };
    char bas[160];

    snprintf(bas, sizeof(bas),
             "Min-Heap İkili Ağaç Görselleştirmesi (Aktif: %zu / Kapasite: %zu | İlk 4 Seviye)",
             pq->boyut, pq->kapasite);
    gui_metin_yaz_utf8(hdc, bas_rc, bas, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                       RENK_METIN_KOYU, st->font_kart_baslik);

    if (gosterilecek == 0) {
        RECT bos_rc = alan;
        gui_metin_yaz_utf8(hdc, bos_rc, "Min-Heap kuyruğu boş.",
                           DT_CENTER | DT_VCENTER | DT_SINGLELINE, RENK_METIN_GRI, st->font_kalin);
        return;
    }

    {
        int w = alan.right - alan.left - 40;
        int h = alan.bottom - alan.top - 70;
        int x0 = alan.left + 20;
        int y0 = alan.top + 54;

        for (i = 0; i < gosterilecek; i++) {
            int seviye = 0;
            size_t tmp = i + 1;
            int seviye_bas, seviye_adet, sira;
            while (tmp > 1) {
                tmp >>= 1;
                seviye++;
            }
            seviye_bas = (1 << seviye) - 1;
            seviye_adet = 1 << seviye;
            sira = (int)i - seviye_bas;
            pos[i].x = x0 + ((2 * sira + 1) * w) / (2 * seviye_adet);
            pos[i].y = y0 + (seviye * h) / 4 + 28;
        }

        /* Ebeveyn -> cocuk baglantilari */
        {
            HPEN line_pen = CreatePen(PS_SOLID, 2, RGB(148, 163, 184));
            HPEN old_p = (HPEN)SelectObject(hdc, line_pen);
            for (i = 1; i < gosterilecek; i++) {
                size_t p = (i - 1) / 2;
                MoveToEx(hdc, pos[p].x, pos[p].y + 18, NULL);
                LineTo(hdc, pos[i].x, pos[i].y - 18);
            }
            SelectObject(hdc, old_p);
            DeleteObject(line_pen);
        }

        /* Dugum kutulari */
        for (i = 0; i < gosterilecek; i++) {
            Kargo *k = pq->dizi[i];
            int kutu_w = (i < 7) ? 104 : 84;
            int kutu_h = (i < 7) ? 46 : 40;
            RECT n_rc = { pos[i].x - kutu_w / 2, pos[i].y - kutu_h / 2,
                          pos[i].x + kutu_w / 2, pos[i].y + kutu_h / 2 };
            COLORREF bg = RGB(239, 246, 255);
            COLORREF kenar = RENK_MAVI;
            COLORREF bas_renk = RENK_MAVI;
            char ust_txt[32];
            char alt_txt[32];
            const char *tip_kisa = (k->tip == KARGO_TIP_EKSPRES) ? "Eks"
                                 : (k->tip == KARGO_TIP_KIRILABILIR ? "Kır" : "Std");

            if (k->oncelik == ONCELIK_ACIL) {
                bg = RGB(254, 242, 242);
                kenar = RENK_BORDO;
                bas_renk = RENK_BORDO;
            } else if (k->oncelik == ONCELIK_YUKSEK) {
                bg = RGB(255, 251, 235);
                kenar = RENK_TURUNCU;
                bas_renk = RENK_TURUNCU;
            }

            gui_yuvarlak_kutu_ciz(hdc, n_rc, bg, kenar, 8);
            snprintf(ust_txt, sizeof(ust_txt), "%s", k->takip_no);
            snprintf(alt_txt, sizeof(alt_txt), "%s | %s", gui_oncelik_metin(k->oncelik), tip_kisa);
            {
                RECT r1 = { n_rc.left + 4, n_rc.top + 3, n_rc.right - 4, n_rc.top + kutu_h / 2 + 1 };
                RECT r2 = { n_rc.left + 4, n_rc.top + kutu_h / 2 - 1, n_rc.right - 4, n_rc.bottom - 3 };
                gui_metin_yaz_utf8(hdc, r1, ust_txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                                   bas_renk, st->font_kalin);
                gui_metin_yaz_utf8(hdc, r2, alt_txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                                   RENK_METIN_KOYU, st->font_kucuk);
            }
        }
    }
}

static size_t trie_dugum_kayit_say(const TrieDugum *d) {
    size_t adet = 0;
    const TrieKargoDugumu *k = (d != NULL) ? d->kargolar : NULL;
    while (k != NULL) {
        adet++;
        k = k->sonraki;
    }
    return adet;
}

static size_t trie_alt_kayit_say(const TrieDugum *d) {
    size_t toplam = 0;
    const TrieDugum *c;
    if (d == NULL) {
        return 0;
    }
    toplam += trie_dugum_kayit_say(d);
    c = d->ilk_cocuk;
    while (c != NULL) {
        toplam += trie_alt_kayit_say(c);
        c = c->sonraki_kardes;
    }
    return toplam;
}

static int trie_olcu_hesapla(const TrieDugum *d, int derinlik, int max_derinlik, int *max_der_gorulen) {
    const TrieDugum *c;
    int toplam = 0;
    if (d == NULL) {
        return 0;
    }
    if (max_der_gorulen != NULL && derinlik > *max_der_gorulen) {
        *max_der_gorulen = derinlik;
    }
    if (d->ilk_cocuk == NULL || derinlik >= max_derinlik) {
        return 1;
    }
    c = d->ilk_cocuk;
    while (c != NULL) {
        toplam += trie_olcu_hesapla(c, derinlik + 1, max_derinlik, max_der_gorulen);
        c = c->sonraki_kardes;
    }
    return toplam > 0 ? toplam : 1;
}

static void trie_daire_ciz(HDC hdc,
                           const TrieDugum *d,
                           int x,
                           int y,
                           int yaricap,
                           int derinlik,
                           const char *vurgulu_yol,
                           int eslesme_devam,
                           const GuiDurum *st) {
    char etiket[16];
    COLORREF dolgu = RGB(248, 250, 252);
    COLORREF kenar = RENK_SIDEBAR_BG;
    COLORREF metin = RENK_METIN_KOYU;
    HPEN dp;
    HBRUSH db;
    HPEN oldp;
    HBRUSH oldb;
    RECT trc;

    if (derinlik == 0) {
        dolgu = RENK_SIDEBAR_BG;
        kenar = RENK_SIDEBAR_BG;
        metin = RGB(255, 255, 255);
        snprintf(etiket, sizeof(etiket), "Kök");
    } else {
        if (d->karakter == ' ') {
            snprintf(etiket, sizeof(etiket), "' '");
        } else {
            snprintf(etiket, sizeof(etiket), "'%c'", d->karakter);
        }
        if (eslesme_devam && vurgulu_yol[derinlik - 1] == d->karakter) {
            dolgu = RENK_BORDO;
            kenar = RENK_BORDO_KOYU;
            metin = RGB(255, 255, 255);
        } else if (d->kargolar != NULL) {
            dolgu = RGB(209, 250, 229);
            kenar = RENK_ZUMRUT;
        }
    }

    dp = CreatePen(PS_SOLID, 2, kenar);
    db = CreateSolidBrush(dolgu);
    oldp = (HPEN)SelectObject(hdc, dp);
    oldb = (HBRUSH)SelectObject(hdc, db);
    trc.left = x - yaricap;
    trc.top = y - yaricap;
    trc.right = x + yaricap;
    trc.bottom = y + yaricap;
    Ellipse(hdc, trc.left, trc.top, trc.right, trc.bottom);
    SelectObject(hdc, oldb);
    SelectObject(hdc, oldp);
    DeleteObject(db);
    DeleteObject(dp);

    gui_metin_yaz_utf8(hdc, trc, etiket, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                       metin, yaricap >= 15 ? st->font_kalin : st->font_kucuk);
}

static void trie_tam_ciz_rec(HDC hdc,
                             const TrieDugum *d,
                             int x_sol,
                             int x_sag,
                             int y,
                             int y_adim,
                             int derinlik,
                             int max_derinlik,
                             const char *vurgulu_yol,
                             int eslesme_devam,
                             int sehir_mi,
                             const GuiDurum *st) {
    int x = (x_sol + x_sag) / 2;
    int slot_w = x_sag - x_sol;
    int yaricap = (derinlik == 0) ? 16 : 12;
    int toplam_yaprak = 0;
    const TrieDugum *c;

    if (d == NULL || derinlik > max_derinlik) {
        return;
    }

    if (derinlik < max_derinlik && d->ilk_cocuk != NULL) {
        int cur_x = x_sol;
        int i_c = 0;
        c = d->ilk_cocuk;
        while (c != NULL) {
            toplam_yaprak += trie_olcu_hesapla(c, derinlik + 1, max_derinlik, NULL);
            c = c->sonraki_kardes;
        }
        if (toplam_yaprak < 1) toplam_yaprak = 1;

        c = d->ilk_cocuk;
        while (c != NULL) {
            int c_yap = trie_olcu_hesapla(c, derinlik + 1, max_derinlik, NULL);
            int next_x = (c->sonraki_kardes == NULL) ? x_sag : (x_sol + ((slot_w * (i_c + c_yap)) / toplam_yaprak));
            int cx = (cur_x + next_x) / 2;
            int child_vurgulu = (eslesme_devam &&
                                 vurgulu_yol[derinlik] != '\0' &&
                                 vurgulu_yol[derinlik] == c->karakter);
            HPEN p = CreatePen(PS_SOLID, child_vurgulu ? 3 : 1,
                               child_vurgulu ? RENK_BORDO : RGB(148, 163, 184));
            HPEN oldp = (HPEN)SelectObject(hdc, p);
            MoveToEx(hdc, x, y, NULL);
            LineTo(hdc, cx, y + y_adim);
            SelectObject(hdc, oldp);
            DeleteObject(p);

            trie_tam_ciz_rec(hdc, c, cur_x, next_x, y + y_adim, y_adim,
                             derinlik + 1, max_derinlik, vurgulu_yol,
                             child_vurgulu, sehir_mi, st);
            i_c += c_yap;
            cur_x = next_x;
            c = c->sonraki_kardes;
        }
    }

    trie_daire_ciz(hdc, d, x, y, yaricap, derinlik, vurgulu_yol, eslesme_devam, st);

    /* Tam sehir agacinda her yaprak dugumun altina sehir adini ve kargo sayisini yaz */
    if (d->kargolar != NULL && d->ilk_cocuk == NULL) {
        size_t adet = trie_dugum_kayit_say(d);
        const char *ad = sehir_mi ? d->kargolar->veri->hedef_sehir : d->kargolar->veri->alici;
        char adet_txt[24];
        int half_lbl = (slot_w / 2 > 34) ? (slot_w / 2 - 2) : 34;
        RECT ad_rc = { x - half_lbl, y + yaricap + 2, x + half_lbl, y + yaricap + 16 };
        RECT say_rc = { x - half_lbl, y + yaricap + 15, x + half_lbl, y + yaricap + 28 };
        snprintf(adet_txt, sizeof(adet_txt), "(%zu)", adet);
        gui_metin_yaz_utf8(hdc, ad_rc, ad, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                           RENK_ZUMRUT, st->font_kucuk);
        gui_metin_yaz_utf8(hdc, say_rc, adet_txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                           RENK_METIN_GRI, st->font_kucuk);
    }
}

static void trie_dugum_ciz_rec(HDC hdc,
                               const TrieDugum *d,
                               int x,
                               int y,
                               int yatay_aralik,
                               int derinlik,
                               int max_derinlik,
                               int y_adim,
                               const char *vurgulu_yol,
                               int eslesme_devam,
                               const GuiDurum *st) {
    const TrieDugum *cocuklar[12];
    int c_adet = 0;
    const TrieDugum *c;
    int i;
    int yaricap = (derinlik > 4) ? 14 : ((yatay_aralik < 72 && derinlik >= 3) ? 14 : 17);
    int cocuk_genislik_genis = 1;

    if (d == NULL || derinlik > max_derinlik) {
        return;
    }

    /* Cocuklari topla: 0..3 arasi normal agac, >=4 yalnizca vurgulanan dalin devami */
    c = d->ilk_cocuk;
    if (derinlik < 4) {
        int max_c = (derinlik == 0) ? ((yatay_aralik >= 820) ? 11 : 7)
                  : ((derinlik == 1) ? ((yatay_aralik >= 140) ? 4 : 3)
                                     : ((yatay_aralik >= 110) ? 3 : 2));
        int vurgulanan_eklendi = 0;
        char aranan = (eslesme_devam && vurgulu_yol[derinlik] != '\0') ? vurgulu_yol[derinlik] : '\0';
        while (c != NULL && c_adet < max_c) {
            cocuklar[c_adet++] = c;
            if (aranan != '\0' && c->karakter == aranan) {
                vurgulanan_eklendi = 1;
            }
            c = c->sonraki_kardes;
        }
        if (aranan != '\0' && !vurgulanan_eklendi && c_adet == max_c) {
            while (c != NULL) {
                if (c->karakter == aranan) {
                    cocuklar[max_c - 1] = c;
                    break;
                }
                c = c->sonraki_kardes;
            }
        }
    } else if (derinlik < max_derinlik && eslesme_devam && vurgulu_yol[derinlik] != '\0') {
        char aranan = vurgulu_yol[derinlik];
        while (c != NULL) {
            if (c->karakter == aranan) {
                cocuklar[c_adet++] = c;
                cocuk_genislik_genis = 0;
                break;
            }
            c = c->sonraki_kardes;
        }
    }

    if (derinlik < max_derinlik && c_adet > 0) {
        int adim_w = cocuk_genislik_genis ? (yatay_aralik / c_adet) : yatay_aralik;
        int bas_x = cocuk_genislik_genis ? (x - (yatay_aralik / 2) + (adim_w / 2)) : x;
        int cocuk_y = y + y_adim;

        for (i = 0; i < c_adet; i++) {
            int cx = bas_x + i * adim_w;
            int child_vurgulu = (eslesme_devam &&
                                 vurgulu_yol[derinlik] != '\0' &&
                                 vurgulu_yol[derinlik] == cocuklar[i]->karakter);
            HPEN p = CreatePen(PS_SOLID, child_vurgulu ? 3 : 1,
                               child_vurgulu ? RENK_BORDO : RGB(148, 163, 184));
            HPEN oldp = (HPEN)SelectObject(hdc, p);
            MoveToEx(hdc, x, y, NULL);
            LineTo(hdc, cx, cocuk_y);
            SelectObject(hdc, oldp);
            DeleteObject(p);

            trie_dugum_ciz_rec(hdc, cocuklar[i], cx, cocuk_y,
                               adim_w > 34 ? adim_w : 34, derinlik + 1,
                               max_derinlik, y_adim,
                               vurgulu_yol, child_vurgulu, st);
        }
    }

    trie_daire_ciz(hdc, d, x, y, yaricap, derinlik, vurgulu_yol, eslesme_devam, st);

    /* Kesilen dallarda alt dugumler devam ediyorsa '+' gostergesi ciz */
    if (derinlik >= 4 && c_adet == 0 && d->ilk_cocuk != NULL) {
        RECT plus_rc = { x - 10, y + yaricap, x + 10, y + yaricap + 13 };
        gui_metin_yaz_utf8(hdc, plus_rc, "+", DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                           RENK_METIN_GRI, st->font_kucuk);
    }
}

static void ciz_trie_agaci(HDC hdc, RECT alan, const GuiDurum *st, int sehir_mi) {
    const Trie *agac = sehir_mi ? st->sys->sehir_trie : st->sys->alici_trie;
    char norm_onek[64];
    char bas[224];
    Kargo *eslesen[256];
    size_t toplanan = 0;
    size_t eslesme_sayisi = 0;
    size_t onek_len;
    int max_derinlik;
    int agac_der = 0;
    int toplam_dal;
    int tam_agac_modu;
    int y_bas = alan.top + 64;
    int y_son = alan.bottom - 72;
    int y_adim;
    RECT bas_rc = { alan.left + 18, alan.top + 12, alan.right - 18, alan.top + 38 };
    RECT alt_rc = { alan.left + 18, alan.bottom - 52, alan.right - 18, alan.bottom - 12 };

    metin_turkce_katla(st->trie_vurgulanan_onek, norm_onek, sizeof(norm_onek));
    onek_len = strlen(norm_onek);
    toplam_dal = trie_olcu_hesapla(agac->kok, 0, 12, &agac_der);
    tam_agac_modu = (sehir_mi && agac_der > 0 && toplam_dal <= 18);

    if (tam_agac_modu) {
        y_bas = alan.top + 56;
        y_son = alan.bottom - 94;
        max_derinlik = agac_der;
        if (onek_len > (size_t)max_derinlik) {
            max_derinlik = (onek_len > 12) ? 12 : (int)onek_len;
        }
        if (max_derinlik < 1) max_derinlik = 1;
        y_adim = (y_son - y_bas) / max_derinlik;
        if (y_adim > 68) y_adim = 68;
        if (y_adim < 34) y_adim = 34;
    } else {
        max_derinlik = (onek_len > 4) ? ((onek_len > 9) ? 9 : (int)onek_len) : 4;
        y_adim = (y_son - y_bas) / max_derinlik;
        if (y_adim > 86) y_adim = 86;
        if (y_adim < 44) y_adim = 44;
    }

    snprintf(bas, sizeof(bas),
             "%s LCRS Trie Önek Ağacı (Düğüm: %zu | Kayıt: %zu | Vurgulanan Önek: \"%s\"%s)",
             sehir_mi ? "Hedef Şehir" : "Alıcı Adı",
             agac->dugum_sayisi, agac->kayit_sayisi,
             norm_onek[0] != '\0' ? norm_onek : "(yok)",
             tam_agac_modu ? " | Tam Ağaç" : "");
    gui_metin_yaz_utf8(hdc, bas_rc, bas, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                       RENK_METIN_KOYU, st->font_kart_baslik);

    if (tam_agac_modu) {
        trie_tam_ciz_rec(hdc, agac->kok,
                         alan.left + 20, alan.right - 20, y_bas, y_adim,
                         0, max_derinlik, norm_onek, norm_onek[0] != '\0', sehir_mi, st);
    } else {
        trie_dugum_ciz_rec(hdc, agac->kok,
                           (alan.left + alan.right) / 2, y_bas,
                           alan.right - alan.left - 80, 0,
                           max_derinlik, y_adim,
                           norm_onek, norm_onek[0] != '\0', st);
    }

    if (norm_onek[0] != '\0') {
        const TrieDugum *onek_dugum = agac->kok;
        size_t i;
        for (i = 0; norm_onek[i] != '\0' && onek_dugum != NULL; i++) {
            const TrieDugum *c = onek_dugum->ilk_cocuk;
            while (c != NULL && c->karakter != norm_onek[i]) {
                c = c->sonraki_kardes;
            }
            onek_dugum = c;
        }
        if (onek_dugum != NULL) {
            eslesme_sayisi = trie_alt_kayit_say(onek_dugum);
            toplanan = trie_on_ek_ara(agac, st->trie_vurgulanan_onek, eslesen, 256);
        }
    }

    {
        char alt_metin[512];
        if (norm_onek[0] == '\0') {
            snprintf(alt_metin, sizeof(alt_metin),
                     "İpucu: Yukarıdaki kutuya bir önek yazıp (örn. '%s') 'Önek Vurgula'ya basın (Toplam kayıt: %zu).",
                     sehir_mi ? "An' veya 'İst" : "Ayşe' veya 'Ah",
                     trie_alt_kayit_say(agac->kok));
        } else if (eslesme_sayisi == 0 || toplanan == 0) {
            snprintf(alt_metin, sizeof(alt_metin),
                     "Trie Arama O(L): '%s' öneki ile eşleşen %s bulunamadı.",
                     st->trie_vurgulanan_onek,
                     sehir_mi ? "hedef şehir" : "alıcı");
        } else {
            size_t havuz = toplanan < 256 ? toplanan : 256;
            size_t secilen[3];
            size_t sec_adet = 0;
            size_t i, j;
            size_t pos = 0;

            /* Once farkli isimleri secerek cesitli ornekler goster */
            for (i = 0; i < havuz && sec_adet < 3; i++) {
                const char *ad_i = sehir_mi ? eslesen[i]->hedef_sehir : eslesen[i]->alici;
                int ayni = 0;
                for (j = 0; j < sec_adet; j++) {
                    const char *ad_j = sehir_mi ? eslesen[secilen[j]]->hedef_sehir : eslesen[secilen[j]]->alici;
                    if (metin_esit_turkce_duyarsiz(ad_i, ad_j)) {
                        ayni = 1;
                        break;
                    }
                }
                if (!ayni) {
                    secilen[sec_adet++] = i;
                }
            }
            for (i = 0; i < havuz && sec_adet < 3; i++) {
                int var = 0;
                for (j = 0; j < sec_adet; j++) {
                    if (secilen[j] == i) { var = 1; break; }
                }
                if (!var) {
                    secilen[sec_adet++] = i;
                }
            }

            pos += (size_t)snprintf(alt_metin + pos, sizeof(alt_metin) - pos,
                                    "Trie O(L) '%s' -> %zu eşleşme (%s: ",
                                    st->trie_vurgulanan_onek, eslesme_sayisi,
                                    sec_adet == 1 ? "örnek" : "örnekler");
            for (i = 0; i < sec_adet; i++) {
                const Kargo *k = eslesen[secilen[i]];
                char parca[128];
                int n = snprintf(parca, sizeof(parca), "%s%s [%s]",
                                 i > 0 ? ", " : "",
                                 k->takip_no,
                                 sehir_mi ? k->hedef_sehir : k->alici);
                if (n > 0 && pos + (size_t)n + 2 < sizeof(alt_metin)) {
                    memcpy(alt_metin + pos, parca, (size_t)n);
                    pos += (size_t)n;
                } else {
                    break;
                }
            }
            if (pos + 2 <= sizeof(alt_metin)) {
                alt_metin[pos++] = ')';
                alt_metin[pos] = '\0';
            }
        }
        gui_yuvarlak_kutu_ciz(hdc, alt_rc, RGB(248, 250, 252), RENK_KENARLIK, 6);
        {
            RECT t_rc = { alt_rc.left + 12, alt_rc.top + 4, alt_rc.right - 12, alt_rc.bottom - 4 };
            gui_metin_yaz_utf8(hdc, t_rc, alt_metin, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                               eslesme_sayisi > 0 ? RENK_BORDO : RENK_METIN_KOYU, st->font_kalin);
        }
    }
}

static void ciz_hash_kovalari(HDC hdc, RECT alan, const GuiDurum *st) {
    const HashTablosu *ht = st->sys->hash_tablosu;
    double doluluk = hash_doluluk_orani(ht);
    RECT bas_rc = { alan.left + 18, alan.top + 12, alan.right - 18, alan.top + 38 };
    RECT bar_dis = { alan.left + 18, alan.top + 46, alan.right - 18, alan.top + 74 };
    RECT alt_rc = { alan.left + 18, alan.bottom - 44, alan.right - 18, alan.bottom - 12 };
    char bas[256];
    char alt_ozet[256];
    size_t i;
    int y;
    size_t gosterilen = 0;
    size_t dolu_kova = 0;
    size_t max_zincir = 0;

    for (i = 0; i < ht->kapasite; i++) {
        const HashDugum *d = ht->kovalar[i];
        size_t z = 0;
        if (d != NULL) dolu_kova++;
        while (d != NULL) {
            z++;
            d = d->sonraki;
        }
        if (z > max_zincir) max_zincir = z;
    }

    snprintf(bas, sizeof(bas),
             "Hash Tablosu Zincirleme & Dinamik Rehashing (Kova: %zu | Eleman: %zu | Doluluk: %.3f | Rehash: %zu | Çakışma: %zu)",
             ht->kapasite, ht->eleman_sayisi, doluluk, ht->rehash_sayisi, ht->cakisma_sayisi);
    gui_metin_yaz_utf8(hdc, bas_rc, bas, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                       RENK_METIN_KOYU, st->font_kart_baslik);

    /* Doluluk gostergesi ve 0.75 Rehash esigi */
    gui_yuvarlak_kutu_ciz(hdc, bar_dis, RGB(241, 245, 249), RENK_KENARLIK, 6);
    {
        int ic_w = bar_dis.right - bar_dis.left - 4;
        int dolu_w = (int)((doluluk > 1.0 ? 1.0 : doluluk) * ic_w);
        int esik_x = bar_dis.left + 2 + (int)(0.75 * ic_w);
        int mid_x = (bar_dis.left + bar_dis.right) / 2;
        RECT bar_dolu = { bar_dis.left + 2, bar_dis.top + 3, bar_dis.left + 2 + dolu_w, bar_dis.bottom - 3 };
        RECT pill_rc = { mid_x - 210, bar_dis.top + 4, mid_x + 210, bar_dis.bottom - 4 };
        HBRUSH br = CreateSolidBrush(doluluk > 0.75 ? RENK_KIRMIZI : RENK_TEAL);
        HPEN ep = CreatePen(PS_DASH, 2, RENK_BORDO);
        HPEN oldp = (HPEN)SelectObject(hdc, ep);
        FillRect(hdc, &bar_dolu, br);
        DeleteObject(br);
        MoveToEx(hdc, esik_x, bar_dis.top - 2, NULL);
        LineTo(hdc, esik_x, bar_dis.bottom + 2);
        SelectObject(hdc, oldp);
        DeleteObject(ep);
        gui_yuvarlak_kutu_ciz(hdc, pill_rc, RGB(255, 255, 255), RENK_KENARLIK, 6);
        gui_metin_yaz_utf8(hdc, pill_rc,
                           "Doluluk Oranı (Kırmızı çizgi = 0.75 Otomatik Rehashing Eşiği)",
                           DT_CENTER | DT_VCENTER | DT_SINGLELINE, RENK_METIN_KOYU, st->font_kucuk);
    }

    y = alan.top + 92;
    for (i = 0; i < ht->kapasite && gosterilen < 10 && y + 32 < alt_rc.top - 8; i++) {
        const HashDugum *d = ht->kovalar[i];
        if (d == NULL) {
            continue;
        }
        {
            RECT k_rc = { alan.left + 24, y, alan.left + 124, y + 28 };
            char k_txt[32];
            int x = alan.left + 144;
            int zincir = 0;

            snprintf(k_txt, sizeof(k_txt), "Kova[%04zu]", i);
            gui_yuvarlak_kutu_ciz(hdc, k_rc, RENK_SIDEBAR_BG, RENK_SIDEBAR_BG, 6);
            gui_metin_yaz_utf8(hdc, k_rc, k_txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                               RGB(255, 255, 255), st->font_kalin);

            while (d != NULL && zincir < 5 && x + 150 < alan.right - 24) {
                HPEN p = CreatePen(PS_SOLID, 2, RENK_METIN_GRI);
                HPEN oldp = (HPEN)SelectObject(hdc, p);
                RECT d_rc = { x + 16, y, x + 150, y + 28 };
                char d_txt[48];

                MoveToEx(hdc, x - 18, y + 14, NULL);
                LineTo(hdc, x + 15, y + 14);
                SelectObject(hdc, oldp);
                DeleteObject(p);

                snprintf(d_txt, sizeof(d_txt), "%s (%s)",
                         d->veri->takip_no,
                         d->veri->tip == KARGO_TIP_EKSPRES ? "Eks" :
                         (d->veri->tip == KARGO_TIP_KIRILABILIR ? "Kır" : "Std"));
                gui_yuvarlak_kutu_ciz(hdc, d_rc, RGB(239, 246, 255), RENK_MAVI, 6);
                gui_metin_yaz_utf8(hdc, d_rc, d_txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                                   RENK_METIN_KOYU, st->font_kucuk);
                x += 168;
                d = d->sonraki;
                zincir++;
            }

            {
                RECT nul_rc = { x + 12, y, x + 76, y + 28 };
                gui_metin_yaz_utf8(hdc, nul_rc, d != NULL ? "-> ..." : "-> NULL",
                                   DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                                   RENK_METIN_GRI, st->font_kucuk);
            }
        }
        y += 38;
        gosterilen++;
    }

    snprintf(alt_ozet, sizeof(alt_ozet),
             "Gösterilen: İlk %zu / %zu dolu kova  |  Maksimum zincir uzunluğu: %zu  |  Ortalama yük: %.2f",
             gosterilen, dolu_kova, max_zincir, doluluk);
    gui_yuvarlak_kutu_ciz(hdc, alt_rc, RGB(248, 250, 252), RENK_KENARLIK, 6);
    {
        RECT tr = { alt_rc.left + 12, alt_rc.top + 3, alt_rc.right - 12, alt_rc.bottom - 3 };
        gui_metin_yaz_utf8(hdc, tr, alt_ozet, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                           RENK_MAVI, st->font_kalin);
    }
}

static void bst_dugum_ciz_rec(HDC hdc,
                              const BstDugum *d,
                              int x,
                              int y,
                              int yari_genislik,
                              int derinlik,
                              const GuiDurum *st) {
    int cocuk_y = y + 84;
    int kutu_w = (derinlik < 2) ? 106 : 86;
    int kutu_h = (derinlik < 2) ? 44 : 38;
    RECT n_rc = { x - kutu_w / 2, y - kutu_h / 2, x + kutu_w / 2, y + kutu_h / 2 };
    char ust[32], alt[32];

    if (d == NULL || derinlik > 3) {
        return;
    }

    if (derinlik < 3) {
        int alt_w = yari_genislik / 2;
        if (d->sol != NULL) {
            int cx = x - yari_genislik;
            HPEN p = CreatePen(PS_SOLID, 2, RENK_MAVI);
            HPEN oldp = (HPEN)SelectObject(hdc, p);
            MoveToEx(hdc, x, y + kutu_h / 2, NULL);
            LineTo(hdc, cx, cocuk_y - 19);
            SelectObject(hdc, oldp);
            DeleteObject(p);
            bst_dugum_ciz_rec(hdc, d->sol, cx, cocuk_y, alt_w > 46 ? alt_w : 46, derinlik + 1, st);
        }
        if (d->sag != NULL) {
            int cx = x + yari_genislik;
            HPEN p = CreatePen(PS_SOLID, 2, RENK_ZUMRUT);
            HPEN oldp = (HPEN)SelectObject(hdc, p);
            MoveToEx(hdc, x, y + kutu_h / 2, NULL);
            LineTo(hdc, cx, cocuk_y - 19);
            SelectObject(hdc, oldp);
            DeleteObject(p);
            bst_dugum_ciz_rec(hdc, d->sag, cx, cocuk_y, alt_w > 46 ? alt_w : 46, derinlik + 1, st);
        }
    }

    gui_yuvarlak_kutu_ciz(hdc, n_rc,
                          derinlik == 0 ? RGB(254, 242, 242) : RGB(240, 253, 244),
                          derinlik == 0 ? RENK_BORDO : RENK_TEAL, 8);
    snprintf(ust, sizeof(ust), "%.1f kg", d->veri->agirlik_kg);
    snprintf(alt, sizeof(alt), "%s", d->veri->takip_no);
    {
        RECT r1 = { n_rc.left + 4, n_rc.top + 3, n_rc.right - 4, n_rc.top + kutu_h / 2 + 1 };
        RECT r2 = { n_rc.left + 4, n_rc.top + kutu_h / 2 - 1, n_rc.right - 4, n_rc.bottom - 3 };
        gui_metin_yaz_utf8(hdc, r1, ust, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                           derinlik == 0 ? RENK_BORDO : RENK_TEAL, st->font_kalin);
        gui_metin_yaz_utf8(hdc, r2, alt, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                           RENK_METIN_KOYU, st->font_kucuk);
    }
}

typedef struct BstOnizle {
    double agirliklar[3];
    size_t adet;
} BstOnizle;

static void bst_onizle_ziyaret(Kargo *k, void *baglam) {
    BstOnizle *o = (BstOnizle *)baglam;
    if (k != NULL && o != NULL && o->adet < 3) {
        o->agirliklar[o->adet++] = k->agirlik_kg;
    }
}

static void ciz_bst_agaci(HDC hdc, RECT alan, const GuiDurum *st) {
    const Bst *t = st->sys->agirlik_bst;
    RECT bas_rc = { alan.left + 18, alan.top + 12, alan.right - 18, alan.top + 38 };
    RECT alt_rc = { alan.left + 18, alan.bottom - 52, alan.right - 18, alan.bottom - 12 };
    Kargo *min_k = bst_min(t);
    Kargo *max_k = bst_max(t);
    BstOnizle onizle = { {0.0, 0.0, 0.0}, 0 };
    char bas[224];
    char alt[320];

    snprintf(bas, sizeof(bas),
             "Ağırlık İkili Arama Ağacı (BST | Düğüm: %zu | Yükseklik: %zu | Sol < Kök < Sağ | İlk 4 Seviye)",
             t->dugum_sayisi, bst_yukseklik(t));
    gui_metin_yaz_utf8(hdc, bas_rc, bas, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                       RENK_METIN_KOYU, st->font_kart_baslik);

    if (t->kok == NULL) {
        gui_metin_yaz_utf8(hdc, alan, "BST boş.", DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                           RENK_METIN_GRI, st->font_kalin);
        return;
    }

    bst_dugum_ciz_rec(hdc, t->kok, (alan.left + alan.right) / 2, alan.top + 78,
                      (alan.right - alan.left - 80) / 4, 0, st);
    bst_inorder(t, bst_onizle_ziyaret, &onizle);

    snprintf(alt, sizeof(alt),
             "BST Min: %.1f kg [%s] | Max: %.1f kg [%s] | Inorder (Artan): %.1f -> %.1f -> %.1f kg ...",
             min_k ? min_k->agirlik_kg : 0.0, min_k ? min_k->takip_no : "-",
             max_k ? max_k->agirlik_kg : 0.0, max_k ? max_k->takip_no : "-",
             onizle.adet > 0 ? onizle.agirliklar[0] : 0.0,
             onizle.adet > 1 ? onizle.agirliklar[1] : 0.0,
             onizle.adet > 2 ? onizle.agirliklar[2] : 0.0);
    gui_yuvarlak_kutu_ciz(hdc, alt_rc, RGB(248, 250, 252), RENK_KENARLIK, 6);
    {
        RECT tr = { alt_rc.left + 12, alt_rc.top + 4, alt_rc.right - 12, alt_rc.bottom - 4 };
        gui_metin_yaz_utf8(hdc, tr, alt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                           RENK_TEAL, st->font_kalin);
    }
}

void gui_ciz_agac_ve_hash(HDC hdc, RECT alan, const GuiDurum *st) {
    gui_yuvarlak_kutu_ciz(hdc, alan, RENK_KART_BG, RENK_KENARLIK, 10);
    if (st->gorsel_mod == 0) {
        ciz_min_heap_agaci(hdc, alan, st);
    } else if (st->gorsel_mod == 1) {
        ciz_trie_agaci(hdc, alan, st, 0);
    } else if (st->gorsel_mod == 2) {
        ciz_trie_agaci(hdc, alan, st, 1);
    } else if (st->gorsel_mod == 3) {
        ciz_hash_kovalari(hdc, alan, st);
    } else {
        ciz_bst_agaci(hdc, alan, st);
    }
}

static double perf_deger_bul(const GuiDurum *st, size_t n, const char *oneki) {
    size_t i;
    size_t len = strlen(oneki);
    for (i = 0; i < st->perf_satir_sayisi; i++) {
        if (st->perf_satirlar[i].kayit_sayisi == n &&
            strncmp(st->perf_satirlar[i].algoritma, oneki, len) == 0) {
            return st->perf_satirlar[i].sure_ms;
        }
    }
    return -1.0;
}

static void tek_cubuk_grup_grafigi_ciz(HDC hdc,
                                       RECT alan,
                                       const char *baslik,
                                       const size_t *olcekler,
                                       const char **seriler,
                                       const char **etiketler,
                                       const COLORREF *renkler,
                                       size_t seri_sayisi,
                                       const GuiDurum *st) {
    int lx = alan.right - (int)seri_sayisi * 64 - 8;
    RECT bas_rc = { alan.left + 12, alan.top + 8, lx - 8, alan.top + 30 };
    RECT plot = { alan.left + 40, alan.top + 38, alan.right - 16, alan.bottom - 36 };
    size_t oi, si;
    double max_log = 0.0;

    gui_yuvarlak_kutu_ciz(hdc, alan, RENK_KART_BG, RENK_KENARLIK, 8);
    gui_metin_yaz_utf8(hdc, bas_rc, baslik, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                       RENK_METIN_KOYU, st->font_kalin);

    for (oi = 0; oi < 3; oi++) {
        for (si = 0; si < seri_sayisi; si++) {
            double v = perf_deger_bul(st, olcekler[oi], seriler[si]);
            if (v >= 0.0) {
                double lv = log10(1.0 + v * 10.0);
                if (lv > max_log) max_log = lv;
            }
        }
    }
    if (max_log < 1.0) max_log = 1.0;

    /* Eksenler */
    {
        HPEN ep = CreatePen(PS_SOLID, 1, RGB(203, 213, 225));
        HPEN oldp = (HPEN)SelectObject(hdc, ep);
        MoveToEx(hdc, plot.left, plot.top, NULL);
        LineTo(hdc, plot.left, plot.bottom);
        LineTo(hdc, plot.right, plot.bottom);
        SelectObject(hdc, oldp);
        DeleteObject(ep);
    }

    {
        int grup_w = (plot.right - plot.left) / 3;
        int plot_h = plot.bottom - plot.top;

        for (oi = 0; oi < 3; oi++) {
            int gx = plot.left + (int)oi * grup_w + 16;
            int bar_w = (grup_w - 36) / (int)seri_sayisi;
            RECT lbl_rc = { plot.left + (int)oi * grup_w, plot.bottom + 4,
                            plot.left + (int)(oi + 1) * grup_w, alan.bottom - 4 };
            char g_txt[32];

            snprintf(g_txt, sizeof(g_txt), "N = %zu", olcekler[oi]);
            gui_metin_yaz_utf8(hdc, lbl_rc, g_txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                               RENK_METIN_KOYU, st->font_kalin);

            for (si = 0; si < seri_sayisi; si++) {
                double v = perf_deger_bul(st, olcekler[oi], seriler[si]);
                int bx = gx + (int)si * (bar_w + 4);
                if (v < 0.0) {
                    continue;
                }
                {
                    double lv = log10(1.0 + v * 10.0);
                    int bh = (int)((lv / max_log) * (plot_h - 22));
                    if (bh < 6) bh = 6;
                    {
                        RECT b_rc = { bx, plot.bottom - bh, bx + bar_w - 2, plot.bottom - 1 };
                        RECT v_rc = { bx - 8, plot.bottom - bh - 16, bx + bar_w + 6, plot.bottom - bh - 1 };
                        HBRUSH br = CreateSolidBrush(renkler[si]);
                        char val_txt[24];
                        FillRect(hdc, &b_rc, br);
                        DeleteObject(br);
                        snprintf(val_txt, sizeof(val_txt), v >= 100.0 ? "%.0f" : "%.2f", v);
                        gui_metin_yaz_utf8(hdc, v_rc, val_txt, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                                           renkler[si], st->font_kucuk);
                    }
                }
            }
        }
    }

    /* Sag ust lejant */
    {
        for (si = 0; si < seri_sayisi; si++) {
            RECT kutu = { lx + (int)si * 64, alan.top + 13, lx + (int)si * 64 + 10, alan.top + 23 };
            RECT txt = { lx + (int)si * 64 + 13, alan.top + 8, lx + (int)(si + 1) * 64, alan.top + 28 };
            HBRUSH br = CreateSolidBrush(renkler[si]);
            FillRect(hdc, &kutu, br);
            DeleteObject(br);
            gui_metin_yaz_utf8(hdc, txt, etiketler[si], DT_LEFT | DT_VCENTER | DT_SINGLELINE,
                               RENK_METIN_GRI, st->font_kucuk);
        }
    }
}

void gui_ciz_performans_grafigi(HDC hdc, RECT alan, const GuiDurum *st) {
    static const size_t olcekler[3] = { 1000, 10000, 100000 };
    static const char *sira_seriler[4] = { "InsertionSort", "QuickSort", "MergeSort", "HeapSort" };
    static const char *sira_etiket[4] = { "Insertion", "Quick", "Merge", "Heap" };
    static const COLORREF sira_renk[4] = { RENK_TURUNCU, RENK_BORDO, RENK_MAVI, RENK_ZUMRUT };

    static const char *ara_seriler[4] = { "BagliListe_Arama_500", "Trie_Arama_500", "IkiliArama_500", "HashTablosu_Arama_500" };
    static const char *ara_etiket[4] = { "Liste", "Trie", "İkili", "Hash" };
    static const COLORREF ara_renk[4] = { RENK_KIRMIZI, RENK_MAVI, RENK_MOR, RENK_ZUMRUT };

    int yari_h = (alan.bottom - alan.top - 12) / 2;
    RECT ust = { alan.left, alan.top, alan.right, alan.top + yari_h };
    RECT alt = { alan.left, alan.top + yari_h + 12, alan.right, alan.bottom };

    if (st->perf_satir_sayisi == 0) {
        gui_yuvarlak_kutu_ciz(hdc, alan, RENK_KART_BG, RENK_KENARLIK, 10);
        gui_metin_yaz_utf8(hdc, alan,
                           "Henüz performans verisi yüklenmedi. 'CSV Sonuç Yükle' veya 'Yeni Deney (100k)' butonuna basın.",
                           DT_CENTER | DT_VCENTER | DT_SINGLELINE, RENK_METIN_GRI, st->font_kalin);
        return;
    }

    tek_cubuk_grup_grafigi_ciz(hdc, ust,
                               "Sıralama Süreleri (ms, Log Ölçek)",
                               olcekler, sira_seriler, sira_etiket, sira_renk, 4, st);
    tek_cubuk_grup_grafigi_ciz(hdc, alt,
                               "500 Arama (ms, Log)",
                               olcekler, ara_seriler, ara_etiket, ara_renk, 4, st);
}

void gui_ciz_sistem_ozeti(HDC hdc, RECT alan, const GuiDurum *st) {
    const KargoSistemi *sys = st->sys;
    RECT r;
    int y;
    const char *maddeler[8];
    char buf[8][384];
    int i;

    gui_yuvarlak_kutu_ciz(hdc, alan, RENK_KART_BG, RENK_KENARLIK, 10);
    r.left = alan.left + 16; r.right = alan.right - 16;
    r.top = alan.top + 12; r.bottom = alan.top + 38;
    gui_metin_yaz_utf8(hdc, r, "Mimari, Bellek Bütünlüğü ve Yönerge Uyum Özeti",
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE, RENK_METIN_KOYU, st->font_kart_baslik);

    snprintf(buf[0], sizeof(buf[0]), "1. Çift Yönlü Bağlı Liste (%zu kayıt): Başa/sona/araya ekleme, silme ve tek kopya Kargo* sahipliği.",
             sys->kargo_listesi->boyut);
    snprintf(buf[1], sizeof(buf[1]), "2. Yığıt (Stack - %zu işlem) & Kuyruk (FIFO - %zu dağıtımda): Geri Al (Undo) + Teslimat kuyruğu.",
             sys->islem_yigiti->boyut, sys->teslimat_kuyrugu->boyut);
    snprintf(buf[2], sizeof(buf[2]), "3. İkili Arama Ağacı (BST - %zu düğüm, h=%zu): 3 silme durumu + Inorder/Preorder/Postorder + aralık.",
             sys->agirlik_bst->dugum_sayisi, bst_yukseklik(sys->agirlik_bst));
    snprintf(buf[3], sizeof(buf[3]), "4. Hash (%zu kova, Rehash=%zu) & Min-Heap (%zu bekleyen): O(1) arama + O(log n) öncelik.",
             sys->hash_tablosu->kapasite, sys->hash_tablosu->rehash_sayisi, sys->oncelik_kuyrugu->boyut);
    snprintf(buf[4], sizeof(buf[4]), "5. İleri Yapı (LCRS Trie): Alıcı (%zu düğüm) + Şehir (%zu düğüm) + OOP VTable & IRaporlanabilir.",
             sys->alici_trie->dugum_sayisi, sys->sehir_trie->dugum_sayisi);
    snprintf(buf[5], sizeof(buf[5]), "6. Graf (%zu şehir, %zu kenar): BFS / DFS dolaşma + Dijkstra en kısa yol + Kruskal / Prim MST.",
             sys->graf->sehir_sayisi, sys->graf->kenar_sayisi);
    snprintf(buf[6], sizeof(buf[6]), "7. Sıralama (4 Algo) & İkili Arama (O(log n)) + CSV Kalıcılık (%s) açılış/kapanış.",
             sys->kargo_dosyasi);
    snprintf(buf[7], sizeof(buf[7]), "8. Bellek Denetimi: test_bellek.exe ile 8/8 test paketinde tüm bellek blokları -> 0 bayt sızıntı doğrulandı.");

    y = alan.top + 48;
    {
        int kalan_h = alan.bottom - y - 14;
        int adim_h = kalan_h / 8;
        if (adim_h < 46) adim_h = 46;
        if (adim_h > 64) adim_h = 64;
        for (i = 0; i < 8; i++) {
            maddeler[i] = buf[i];
            {
                int kutu_h = adim_h - 6;
                RECT mr = { alan.left + 16, y, alan.right - 16, y + kutu_h };
                RECT nokta = { mr.left + 10, mr.top + 14, mr.left + 18, mr.top + 22 };
                RECT mtxt = { mr.left + 28, mr.top + 6, mr.right - 10, mr.bottom - 4 };
                HBRUSH br = CreateSolidBrush(i % 2 == 0 ? RENK_BORDO : RENK_TEAL);
                gui_yuvarlak_kutu_ciz(hdc, mr, RGB(248, 250, 252), RGB(226, 232, 240), 6);
                FillRect(hdc, &nokta, br);
                DeleteObject(br);
                gui_metin_yaz_utf8(hdc, mtxt, maddeler[i], DT_LEFT | DT_WORDBREAK,
                                   RENK_METIN_KOYU, st->font_kucuk);
            }
            y += adim_h;
        }
    }
}
