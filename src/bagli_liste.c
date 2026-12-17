#include "bagli_liste.h"

#include <stdio.h>
#include <stdlib.h>

BagliListe *bagli_liste_olustur(void) {
    BagliListe *liste = (BagliListe *)malloc(sizeof(BagliListe));
    if (liste == NULL) {
        return NULL;
    }
    liste->bas = NULL;
    liste->son = NULL;
    liste->boyut = 0;
    return liste;
}

int bagli_liste_ekle_sona(BagliListe *liste, Kargo *kargo) {
    ListeDugum *yeni;

    if (liste == NULL || kargo == NULL) {
        return 0;
    }

    yeni = (ListeDugum *)malloc(sizeof(ListeDugum));
    if (yeni == NULL) {
        return 0;
    }

    yeni->veri = kargo;
    yeni->onceki = liste->son;
    yeni->sonraki = NULL;

    if (liste->son != NULL) {
        liste->son->sonraki = yeni;
    } else {
        liste->bas = yeni;
    }
    liste->son = yeni;
    liste->boyut++;
    return 1;
}

int bagli_liste_ekle_basa(BagliListe *liste, Kargo *kargo) {
    ListeDugum *yeni;

    if (liste == NULL || kargo == NULL) {
        return 0;
    }

    yeni = (ListeDugum *)malloc(sizeof(ListeDugum));
    if (yeni == NULL) {
        return 0;
    }

    yeni->veri = kargo;
    yeni->onceki = NULL;
    yeni->sonraki = liste->bas;

    if (liste->bas != NULL) {
        liste->bas->onceki = yeni;
    } else {
        liste->son = yeni;
    }
    liste->bas = yeni;
    liste->boyut++;
    return 1;
}

int bagli_liste_ekle_araya(BagliListe *liste, size_t indeks, Kargo *kargo) {
    ListeDugum *hedef;
    ListeDugum *yeni;
    size_t i;

    if (liste == NULL || kargo == NULL) {
        return 0;
    }
    if (indeks == 0) {
        return bagli_liste_ekle_basa(liste, kargo);
    }
    if (indeks >= liste->boyut) {
        return bagli_liste_ekle_sona(liste, kargo);
    }

    /* indeks. siradaki dugumun hemen onune eklenir */
    hedef = liste->bas;
    for (i = 0; i < indeks && hedef != NULL; i++) {
        hedef = hedef->sonraki;
    }
    if (hedef == NULL) {
        return bagli_liste_ekle_sona(liste, kargo);
    }

    yeni = (ListeDugum *)malloc(sizeof(ListeDugum));
    if (yeni == NULL) {
        return 0;
    }
    yeni->veri = kargo;
    yeni->sonraki = hedef;
    yeni->onceki = hedef->onceki;
    hedef->onceki->sonraki = yeni;
    hedef->onceki = yeni;
    liste->boyut++;
    return 1;
}

Kargo *bagli_liste_ara(const BagliListe *liste, const char *takip_no) {
    ListeDugum *gecici;

    if (liste == NULL || takip_no == NULL) {
        return NULL;
    }

    gecici = liste->bas;
    while (gecici != NULL) {
        if (metin_esit_duyarsiz(gecici->veri->takip_no, takip_no)) {
            return gecici->veri;
        }
        gecici = gecici->sonraki;
    }
    return NULL;
}

int bagli_liste_sil(BagliListe *liste, const char *takip_no, int nesneyi_yok_et) {
    ListeDugum *gecici;

    if (liste == NULL || takip_no == NULL) {
        return 0;
    }

    gecici = liste->bas;
    while (gecici != NULL) {
        if (metin_esit_duyarsiz(gecici->veri->takip_no, takip_no)) {
            if (gecici->onceki != NULL) {
                gecici->onceki->sonraki = gecici->sonraki;
            } else {
                liste->bas = gecici->sonraki;
            }

            if (gecici->sonraki != NULL) {
                gecici->sonraki->onceki = gecici->onceki;
            } else {
                liste->son = gecici->onceki;
            }

            if (nesneyi_yok_et && gecici->veri != NULL) {
                kargo_yok_et(gecici->veri);
            }
            free(gecici);
            liste->boyut--;
            return 1;
        }
        gecici = gecici->sonraki;
    }
    return 0;
}

static void liste_baslik_yazdir(void) {
    printf("%-11s | %-17s | %-12s -> %-12s | %-9s | %-10s | %-13s | %-11s\n",
           "Takip No", "Tur", "Kaynak", "Hedef", "Agirlik", "Oncelik", "Durum", "Ucret");
    printf("---------------------------------------------------------------------------------------------------------------\n");
}

void bagli_liste_yazdir(const BagliListe *liste, size_t limit) {
    ListeDugum *gecici;
    size_t sayac = 0;

    if (liste == NULL || liste->boyut == 0) {
        printf("[BILGI] Listelenecek kargo kaydi bulunamadi.\n");
        return;
    }

    liste_baslik_yazdir();
    gecici = liste->bas;
    while (gecici != NULL) {
        if (limit > 0 && sayac >= limit) {
            printf("... (%zu kayit gosterildi, toplam %zu kayit mevcut)\n", sayac, liste->boyut);
            break;
        }
        /* IRaporlanabilir arayuzu uzerinden polimorfik ozet yazdirma */
        arayuz_ozet_yazdir(kargo_rapor_arayuzu(gecici->veri));
        sayac++;
        gecici = gecici->sonraki;
    }
}

void bagli_liste_duruma_gore_yazdir(const BagliListe *liste, KargoDurumu durum, size_t limit) {
    ListeDugum *gecici;
    size_t sayac = 0;

    if (liste == NULL || liste->boyut == 0) {
        printf("[BILGI] Kayit bulunamadi.\n");
        return;
    }

    liste_baslik_yazdir();
    gecici = liste->bas;
    while (gecici != NULL) {
        if (gecici->veri->durum == durum) {
            if (limit > 0 && sayac >= limit) {
                printf("... (ilk %zu eslesen kayit gosterildi)\n", sayac);
                break;
            }
            arayuz_ozet_yazdir(kargo_rapor_arayuzu(gecici->veri));
            sayac++;
        }
        gecici = gecici->sonraki;
    }
    if (sayac == 0) {
        printf("[BILGI] '%s' durumunda kayit bulunamadi.\n", kargo_durumu_metin(durum));
    }
}

void bagli_liste_yok_et(BagliListe *liste, int nesneleri_yok_et) {
    ListeDugum *gecici;
    ListeDugum *sonraki;

    if (liste == NULL) {
        return;
    }

    gecici = liste->bas;
    while (gecici != NULL) {
        sonraki = gecici->sonraki;
        if (nesneleri_yok_et && gecici->veri != NULL) {
            kargo_yok_et(gecici->veri);
        }
        free(gecici);
        gecici = sonraki;
    }
    free(liste);
}
