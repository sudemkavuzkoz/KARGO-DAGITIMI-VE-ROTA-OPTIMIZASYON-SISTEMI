#ifndef DOSYA_ISLEMLERI_H
#define DOSYA_ISLEMLERI_H

#include "bagli_liste.h"
#include "graf.h"
#include "hash_tablosu.h"
#include "oncelik_kuyrugu.h"
#include "trie.h"

/**
 * Rotalari CSV dosyasindan okur ve SehirGrafi'ni doldurur.
 * Dosya yoksa programi cokertmez, bilgilendirme mesaji verir.
 * Donus: yuklenen rota sayisi (>=0), dosya yoksa -1.
 */
int dosya_rotalari_yukle(const char *dosya_yolu, SehirGrafi *graf);

/**
 * Kargolari CSV dosyasindan okur; BagliListe, HashTablosu, (beklemedekileri)
 * OncelikKuyrugu ve istege bagli Trie yapilarina ekler.
 * Dosya yoksa programi cokertmez, bilgilendirme mesaji verir.
 * Donus: yuklenen kargo sayisi (>=0), dosya yoksa -1.
 */
int dosya_kargolari_yukle(const char *dosya_yolu,
                          BagliListe *liste,
                          HashTablosu *hash_tablosu,
                          OncelikKuyrugu *oncelik_kuyrugu,
                          Trie *alici_trie,
                          Trie *sehir_trie,
                          unsigned long *sonraki_sira);

/**
 * Program kapanisinda veya kullanici talebinde guncel rota ve kargo
 * verilerini CSV formatinda diske kaydeder (Bolum 3.5).
 */
int dosya_rotalari_kaydet(const char *dosya_yolu, const SehirGrafi *graf);
int dosya_kargolari_kaydet(const char *dosya_yolu, const BagliListe *liste);

/**
 * Test ve olcek deneyleri icin gecerli rotalar uzerinden N kayitlik CSV veri seti uretir.
 */
int dosya_sentetik_kargo_csv_uret(const char *dosya_yolu, const SehirGrafi *graf, size_t adet);

#endif /* DOSYA_ISLEMLERI_H */
