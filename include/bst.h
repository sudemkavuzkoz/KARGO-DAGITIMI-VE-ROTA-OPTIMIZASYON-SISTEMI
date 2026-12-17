#ifndef BST_H
#define BST_H

#include "kargo.h"
#include <stddef.h>

/**
 * Ikili Arama Agaci (Binary Search Tree - BST): Agirlik Indeksi
 *
 * Kargolar (agirlik_kg, takip_no) bilesik anahtarina gore siralanir. Boylece
 *  - agirlik araligi sorgulari (orn. 5-15 kg arasi kargolar) O(h + k),
 *  - siralanmis (inorder) agirlik listesi, en hafif / en agir kargo (min / max)
 * hizli bulunur. Silme islemi 3 durumu da destekler:
 *  (1) yaprak dugum, (2) tek cocuklu dugum, (3) iki cocuklu dugum (inorder ardil).
 * Dolasma: inorder, preorder, postorder. Agac kargo nesnelerinin sahibi degildir.
 */
typedef struct BstDugum {
    Kargo *veri;
    struct BstDugum *sol;
    struct BstDugum *sag;
} BstDugum;

typedef struct Bst {
    BstDugum *kok;
    size_t dugum_sayisi;
} Bst;

typedef void (*BstZiyaretci)(Kargo *kargo, void *baglam);

Bst *bst_olustur(void);
int bst_ekle(Bst *t, Kargo *kargo);
Kargo *bst_ara(const Bst *t, double agirlik_kg, const char *takip_no);
int bst_sil(Bst *t, const Kargo *kargo);

Kargo *bst_min(const Bst *t);
Kargo *bst_max(const Bst *t);
size_t bst_yukseklik(const Bst *t);

void bst_inorder(const Bst *t, BstZiyaretci ziyaretci, void *baglam);
void bst_preorder(const Bst *t, BstZiyaretci ziyaretci, void *baglam);
void bst_postorder(const Bst *t, BstZiyaretci ziyaretci, void *baglam);

/* [min_kg, max_kg] araligindaki kargolari artan agirlik sirasiyla toplar; toplam eslesme sayisini doner. */
size_t bst_aralik_sorgu(const Bst *t, double min_kg, double max_kg, Kargo **sonuclar, size_t max_sonuc);

void bst_gorsellestir(const Bst *t, size_t max_derinlik, size_t max_satir);
void bst_yok_et(Bst *t);

#endif /* BST_H */
