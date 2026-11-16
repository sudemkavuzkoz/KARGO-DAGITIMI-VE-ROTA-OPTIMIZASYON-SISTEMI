#ifndef DOSYA_ISLEMLERI_H
#define DOSYA_ISLEMLERI_H

#include "bagli_liste.h"
#include "graf.h"
#include "hash_tablosu.h"
#include "oncelik_kuyrugu.h"

/**
 * Rotalari CSV dosyasindan okur ve SehirGrafi'ni doldurur.
 * Dosya yoksa programi cokertmez, bilgilendirme mesaji verir.
 * Donus: yuklenen rota sayisi (>=0), dosya yoksa -1.
 */
int dosya_rotalari_yukle(const char *dosya_yolu, SehirGrafi *graf);

/**
 * Kargolari CSV dosyasindan okur; BagliListe, HashTablosu ve (beklemedekileri)
 * OncelikKuyrugu yapilarina ekler.
 * Dosya yoksa programi cokertmez, bilgilendirme mesaji verir.
 * Donus: yuklenen kargo sayisi (>=0), dosya yoksa -1.
 *
 * TODO (Final Surumu): Program kapanisinda guncel tum kayitlari CSV formatinda
 * diske geri yazan dosya_rotalari_kaydet ve dosya_kargolari_kaydet fonksiyonlari
 * ile 1.000-100.000 kayitlik performans test dosyasi uretimi eklenecektir.
 */
int dosya_kargolari_yukle(const char *dosya_yolu,
                          BagliListe *liste,
                          HashTablosu *hash_tablosu,
                          OncelikKuyrugu *oncelik_kuyrugu,
                          unsigned long *sonraki_sira);

#endif /* DOSYA_ISLEMLERI_H */
