====================================================================
BLG203 VERI YAPILARI - DONEM PROJESI (ARA SURUM)
Kargo Dagitim ve Rota Optimizasyon Sistemi
====================================================================
Ogrenci : Sudem Kavuzkoz (241201023)
Dil     : C (ISO C99 - Hazir koleksiyon/STL kutuphanesi kullanilmamistir)

1. PROJE DIZIN YAPISI
---------------------
- include/ : Baslik dosyalari (.h)
- src/     : Kaynak kodlar (.c)
- tests/   : Otomatik birim ve entegrasyon testleri (test_birim.c)
- veri/    : Baslangic ornek CSV dosyalari (rotalar.csv ve 30 kayitli kargolar.csv)
- docs/    : Baslangic UML sinif diyagrami (.puml, .png) ve Ara Rapor (.md)

2. DERLEME TALIMATLARI (GCC / MinGW-w64)
----------------------------------------
Dogrulanan Derleyici:
  gcc.exe (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r3) 16.2.0

Ana Uygulama Derleme:
  gcc -std=c99 -Wall -Wextra -Werror -pedantic -O2 -Iinclude src/ortak.c src/arayuz.c src/kargo.c src/bagli_liste.c src/hash_tablosu.c src/oncelik_kuyrugu.c src/graf.c src/dosya_islemleri.c src/sistem.c src/main.c -o kargo_sistemi.exe -lm

Birim Testlerini Derleme:
  gcc -std=c99 -Wall -Wextra -Werror -pedantic -O2 -Iinclude src/ortak.c src/arayuz.c src/kargo.c src/bagli_liste.c src/hash_tablosu.c src/oncelik_kuyrugu.c src/graf.c src/dosya_islemleri.c src/sistem.c tests/test_birim.c -o test_birim.exe -lm

3. CALISTIRMA
-------------
  ./test_birim.exe
  ./kargo_sistemi.exe

4. ARA SURUM KAPSAMI VE EK PUAN (BOLUM 7) PLANI
-----------------------------------------------
- Ara Surumde Tamamlananlar:
  * BagliListe, HashTablosu, Min-Heap OncelikKuyrugu, Komsuluk Listeli SehirGrafi
    icin temel ekleme, silme, arama ve listeleme islemleri
  * Soyut Kargo sinifi, StandartKargo/EkspresKargo kalitimi ve polimorfizmi
  * IRaporlanabilir arayuzu ve baslangic CSV dosya okuma (dosya yoksa uyari)
  * Bolum 7 Ek Puan: Min-Heap ASCII agac cizimi, Hash kova zincirleme gorsellestirme
    ve Git surum kontrol baslangici
- Final Surumune Planlananlar:
  * Dijkstra en kisa yol ve MST (Prim/Kruskal) algoritmalari
  * Siralama algoritmalari (QuickSort/MergeSort/HeapSort) ve 1.000-100.000 kayit testleri
  * Trie/AVL ileri veri yapisi ile alici/sehir on ek arama
  * Hash rehashing, kapanista CSV yazma, 3. alt sinif (KirilabilirKargo) ve bellek
    sizintisi dogrulama raporu
====================================================================
