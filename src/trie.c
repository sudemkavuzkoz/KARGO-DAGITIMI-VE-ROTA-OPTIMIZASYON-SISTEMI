#include "trie.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

static void metin_normalize_et(const char *girdi, char *cikti, size_t boyut) {
    size_t i = 0;
    size_t j = 0;

    if (girdi == NULL || cikti == NULL || boyut == 0) {
        if (cikti != NULL && boyut > 0) {
            cikti[0] = '\0';
        }
        return;
    }

    while (girdi[i] != '\0' && j + 1 < boyut) {
        unsigned char c = (unsigned char)girdi[i];
        unsigned char next = (unsigned char)girdi[i + 1];

        /* UTF-8 Turkce karakterleri ASCII esdegerine katla (duyarliligi arttir) */
        if (c == 0xC3) {
            if (next == 0x87 || next == 0xA7) { cikti[j++] = 'c'; i += 2; continue; }
            if (next == 0x96 || next == 0xB6) { cikti[j++] = 'o'; i += 2; continue; }
            if (next == 0x9C || next == 0xBC) { cikti[j++] = 'u'; i += 2; continue; }
        } else if (c == 0xC4) {
            if (next == 0x9E || next == 0x9F) { cikti[j++] = 'g'; i += 2; continue; }
            if (next == 0xB0 || next == 0xB1) { cikti[j++] = 'i'; i += 2; continue; }
        } else if (c == 0xC5) {
            if (next == 0x9E || next == 0x9F) { cikti[j++] = 's'; i += 2; continue; }
        }

        cikti[j++] = (char)tolower(c);
        i++;
    }
    cikti[j] = '\0';
}

static TrieDugum *trie_dugum_olustur(char karakter) {
    TrieDugum *d = (TrieDugum *)malloc(sizeof(TrieDugum));
    if (d == NULL) {
        return NULL;
    }
    d->karakter = karakter;
    d->ilk_cocuk = NULL;
    d->sonraki_kardes = NULL;
    d->kargolar = NULL;
    return d;
}

static TrieDugum *cocuk_bul(const TrieDugum *ebeveyn, char ch) {
    TrieDugum *c = ebeveyn->ilk_cocuk;
    while (c != NULL) {
        if (c->karakter == ch) {
            return c;
        }
        c = c->sonraki_kardes;
    }
    return NULL;
}

static TrieDugum *cocuk_ekle_sirali(Trie *t, TrieDugum *ebeveyn, char ch) {
    TrieDugum *mevcut = cocuk_bul(ebeveyn, ch);
    TrieDugum *yeni;
    TrieDugum *onceki = NULL;
    TrieDugum *gecici;

    if (mevcut != NULL) {
        return mevcut;
    }

    yeni = trie_dugum_olustur(ch);
    if (yeni == NULL) {
        return NULL;
    }

    gecici = ebeveyn->ilk_cocuk;
    while (gecici != NULL && (unsigned char)gecici->karakter < (unsigned char)ch) {
        onceki = gecici;
        gecici = gecici->sonraki_kardes;
    }

    if (onceki == NULL) {
        yeni->sonraki_kardes = ebeveyn->ilk_cocuk;
        ebeveyn->ilk_cocuk = yeni;
    } else {
        yeni->sonraki_kardes = gecici;
        onceki->sonraki_kardes = yeni;
    }

    t->dugum_sayisi++;
    return yeni;
}

Trie *trie_olustur(void) {
    Trie *t = (Trie *)malloc(sizeof(Trie));
    if (t == NULL) {
        return NULL;
    }
    t->kok = trie_dugum_olustur('\0');
    if (t->kok == NULL) {
        free(t);
        return NULL;
    }
    t->dugum_sayisi = 1;
    t->kayit_sayisi = 0;
    return t;
}

int trie_ekle(Trie *t, const char *anahtar, Kargo *kargo) {
    char norm[128];
    TrieDugum *cur;
    TrieKargoDugumu *k_gecici;
    TrieKargoDugumu *yeni_kayit;
    size_t i;

    if (t == NULL || anahtar == NULL || kargo == NULL || anahtar[0] == '\0') {
        return 0;
    }

    metin_normalize_et(anahtar, norm, sizeof(norm));
    if (norm[0] == '\0') {
        return 0;
    }

    cur = t->kok;
    for (i = 0; norm[i] != '\0'; i++) {
        cur = cocuk_ekle_sirali(t, cur, norm[i]);
        if (cur == NULL) {
            return 0;
        }
    }

    k_gecici = cur->kargolar;
    while (k_gecici != NULL) {
        if (k_gecici->veri == kargo) {
            return 0;
        }
        k_gecici = k_gecici->sonraki;
    }

    yeni_kayit = (TrieKargoDugumu *)malloc(sizeof(TrieKargoDugumu));
    if (yeni_kayit == NULL) {
        return 0;
    }
    yeni_kayit->veri = kargo;
    yeni_kayit->sonraki = cur->kargolar;
    cur->kargolar = yeni_kayit;
    t->kayit_sayisi++;
    return 1;
}

static int trie_sil_rec(Trie *t, TrieDugum *dugum, const char *anahtar, size_t derinlik,
                        const Kargo *kargo, int *silindi) {
    if (dugum == NULL) {
        return 0;
    }

    if (anahtar[derinlik] == '\0') {
        TrieKargoDugumu *cur = dugum->kargolar;
        TrieKargoDugumu *onceki = NULL;
        while (cur != NULL) {
            if (cur->veri == kargo) {
                if (onceki == NULL) {
                    dugum->kargolar = cur->sonraki;
                } else {
                    onceki->sonraki = cur->sonraki;
                }
                free(cur);
                t->kayit_sayisi--;
                *silindi = 1;
                break;
            }
            onceki = cur;
            cur = cur->sonraki;
        }
    } else {
        TrieDugum *c = dugum->ilk_cocuk;
        TrieDugum *onceki_c = NULL;
        while (c != NULL && c->karakter != anahtar[derinlik]) {
            onceki_c = c;
            c = c->sonraki_kardes;
        }
        if (c != NULL) {
            if (trie_sil_rec(t, c, anahtar, derinlik + 1, kargo, silindi)) {
                if (onceki_c == NULL) {
                    dugum->ilk_cocuk = c->sonraki_kardes;
                } else {
                    onceki_c->sonraki_kardes = c->sonraki_kardes;
                }
                free(c);
                t->dugum_sayisi--;
            }
        }
    }

    /* Kok degilse ve bos kaldiysa silinebilir */
    return (derinlik > 0 && dugum->ilk_cocuk == NULL && dugum->kargolar == NULL) ? 1 : 0;
}

int trie_sil(Trie *t, const char *anahtar, const Kargo *kargo) {
    char norm[128];
    int silindi = 0;

    if (t == NULL || anahtar == NULL || kargo == NULL || anahtar[0] == '\0') {
        return 0;
    }
    metin_normalize_et(anahtar, norm, sizeof(norm));
    if (norm[0] == '\0') {
        return 0;
    }

    trie_sil_rec(t, t->kok, norm, 0, kargo, &silindi);
    return silindi;
}

static void trie_alt_agac_topla(const TrieDugum *dugum, Kargo **sonuclar,
                                size_t max_sonuc, size_t *toplam_sayac) {
    const TrieKargoDugumu *k;
    const TrieDugum *c;

    if (dugum == NULL) {
        return;
    }

    k = dugum->kargolar;
    while (k != NULL) {
        if (sonuclar != NULL && *toplam_sayac < max_sonuc) {
            sonuclar[*toplam_sayac] = k->veri;
        }
        (*toplam_sayac)++;
        k = k->sonraki;
    }

    c = dugum->ilk_cocuk;
    while (c != NULL) {
        trie_alt_agac_topla(c, sonuclar, max_sonuc, toplam_sayac);
        c = c->sonraki_kardes;
    }
}

size_t trie_on_ek_ara(const Trie *t, const char *on_ek, Kargo **sonuclar, size_t max_sonuc) {
    char norm[128];
    const TrieDugum *cur;
    size_t i;
    size_t sayac = 0;

    if (t == NULL || on_ek == NULL || t->kok == NULL) {
        return 0;
    }

    metin_normalize_et(on_ek, norm, sizeof(norm));
    cur = t->kok;
    for (i = 0; norm[i] != '\0'; i++) {
        cur = cocuk_bul(cur, norm[i]);
        if (cur == NULL) {
            return 0;
        }
    }

    trie_alt_agac_topla(cur, sonuclar, max_sonuc, &sayac);
    return sayac;
}

static void trie_dal_yazdir(const TrieDugum *dugum, const char *on_ek, int son_mu,
                            size_t derinlik, size_t max_derinlik, size_t *kalan_satir) {
    char yeni_on_ek[256];
    const TrieDugum *c;
    size_t kayit_say = 0;
    const TrieKargoDugumu *k;

    if (dugum == NULL || *kalan_satir == 0) {
        return;
    }

    k = dugum->kargolar;
    while (k != NULL) {
        kayit_say++;
        k = k->sonraki;
    }

    if (derinlik == 0) {
        printf("[Trie Kok] (Toplam Dugum: ..., Kayit: ...)\n");
    } else {
        printf("%s%s'%c'", on_ek, son_mu ? "`-- " : "|-- ", dugum->karakter);
        if (kayit_say > 0) {
            printf(" [* %zu kargo: %s]", kayit_say, dugum->kargolar->veri->alici);
        }
        printf("\n");
        (*kalan_satir)--;
    }

    if (derinlik >= max_derinlik || *kalan_satir == 0) {
        return;
    }

    if (derinlik == 0) {
        snprintf(yeni_on_ek, sizeof(yeni_on_ek), "  ");
    } else {
        snprintf(yeni_on_ek, sizeof(yeni_on_ek), "%s%s", on_ek, son_mu ? "    " : "|   ");
    }

    c = dugum->ilk_cocuk;
    while (c != NULL && *kalan_satir > 0) {
        int bu_son = (c->sonraki_kardes == NULL);
        trie_dal_yazdir(c, yeni_on_ek, bu_son, derinlik + 1, max_derinlik, kalan_satir);
        c = c->sonraki_kardes;
    }
}

void trie_gorsellestir(const Trie *t, size_t max_derinlik, size_t max_satir) {
    size_t kalan;
    const TrieDugum *c;

    if (t == NULL || t->kok == NULL || t->kayit_sayisi == 0) {
        printf("[BILGI] Trie agaci bos.\n");
        return;
    }

    printf("\n=== ALICI ONEK TRIE AGACI (Dugum: %zu | Kayit: %zu) ===\n",
           t->dugum_sayisi, t->kayit_sayisi);
    printf("[Kok]\n");
    kalan = max_satir > 0 ? max_satir : 25;
    c = t->kok->ilk_cocuk;
    while (c != NULL && kalan > 0) {
        trie_dal_yazdir(c, "  ", c->sonraki_kardes == NULL, 1, max_derinlik, &kalan);
        c = c->sonraki_kardes;
    }
}

static void trie_dugum_yok_et(TrieDugum *dugum) {
    TrieDugum *c;
    TrieKargoDugumu *k;

    if (dugum == NULL) {
        return;
    }

    c = dugum->ilk_cocuk;
    while (c != NULL) {
        TrieDugum *sonraki_c = c->sonraki_kardes;
        trie_dugum_yok_et(c);
        c = sonraki_c;
    }

    k = dugum->kargolar;
    while (k != NULL) {
        TrieKargoDugumu *sonraki_k = k->sonraki;
        free(k);
        k = sonraki_k;
    }
    free(dugum);
}

void trie_yok_et(Trie *t) {
    if (t == NULL) {
        return;
    }
    trie_dugum_yok_et(t->kok);
    free(t);
}
