====================================================================
BLG203 VERI YAPILARI - DONEM PROJESI (FINAL SURUM v1.0)
Kargo Dagitim ve Rota Optimizasyon Sistemi
====================================================================
Ogrenci : Sudem Kavuzkoz (241201023) - Bilgisayar Muhendisligi
Dil     : C (ISO C99 - Hazir veri yapisi / STL / GLib kullanilmamistir)

1. PROJE DIZIN YAPISI
---------------------
- kaynak_kod/ (ZIP tesliminde) veya proje koku:
  * include/ : Moduler baslik dosyalari (bagli_liste.h, islem_yigiti.h,
               teslimat_kuyrugu.h, bst.h, hash_tablosu.h, oncelik_kuyrugu.h,
               graf.h, trie.h, siralama.h, dosya_islemleri.h, sistem.h, gui.h)
  * src/     : Sifirdan gelistirilmis veri yapilari, algoritmalar, konsol (sistem.c)
               ve Win32 Native Grafik Arayuz (gui.c, gui_gorsel.c, gui_main.c)
  * tests/   : 8/8 Birim test paketi (test_birim.c) ve C bellek sizinti izleyici
  * Makefile : Otomatik derleme, gui, test ve memcheck kurallari
- veri/      : Rotalar (rotalar.csv), 1.000 kayitlik ana kargo seti (kargolar.csv),
               30 kayitlik kucuk ornek (kargolar_ornek30.csv) ve deneysel olcumler
               (performans_sonuclari.csv)
- Rapor.pdf, Sunum.pptx : Teknik final raporu ve proje sunumu

(Not: Hem kargo_sistemi.exe hem de kargo_gui.exe proje kokunden veya kaynak_kod/
 dizini icinden calistirildiginda veri/ ve ../veri/ yollarini otomatik bulur.)

2. DERLEME TALIMATLARI (GCC / MinGW-w64 / Make)
-----------------------------------------------
Gelistirme Ortami (IDE): Visual Studio Code + PowerShell Terminali
Dogrulanan Derleyici   :
  gcc.exe (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r3) 16.2.0

A) Masasustu Grafik Arayuzu (Win32 Native GUI) Derleme:
  gcc -std=c99 -Wall -Wextra -Werror -pedantic -O2 -Iinclude src/ortak.c src/arayuz.c src/kargo.c src/bagli_liste.c src/hash_tablosu.c src/oncelik_kuyrugu.c src/graf.c src/trie.c src/bst.c src/islem_yigiti.c src/teslimat_kuyrugu.c src/siralama.c src/dosya_islemleri.c src/sistem.c src/gui.c src/gui_gorsel.c src/gui_main.c -o kargo_gui.exe -mwindows -lcomctl32 -lgdi32 -luser32 -lm

B) Konsol Uygulamasi Derleme:
  gcc -std=c99 -Wall -Wextra -Werror -pedantic -O2 -Iinclude src/ortak.c src/arayuz.c src/kargo.c src/bagli_liste.c src/hash_tablosu.c src/oncelik_kuyrugu.c src/graf.c src/trie.c src/bst.c src/islem_yigiti.c src/teslimat_kuyrugu.c src/siralama.c src/dosya_islemleri.c src/sistem.c src/main.c -o kargo_sistemi.exe -lm

C) Birim Testlerini Derleme (8/8 Paket):
  gcc -std=c99 -Wall -Wextra -Werror -pedantic -O2 -Iinclude src/ortak.c src/arayuz.c src/kargo.c src/bagli_liste.c src/hash_tablosu.c src/oncelik_kuyrugu.c src/graf.c src/trie.c src/bst.c src/islem_yigiti.c src/teslimat_kuyrugu.c src/siralama.c src/dosya_islemleri.c src/sistem.c tests/test_birim.c -o test_birim.exe -lm

D) Dinamik Bellek Sizinti Dogrulamasi (make memcheck):
  gcc -std=c99 -Wall -Wextra -Werror -pedantic -O2 -Iinclude -DBELLEK_DENETIM -include tests/bellek_izleyici.h src/ortak.c src/arayuz.c src/kargo.c src/bagli_liste.c src/hash_tablosu.c src/oncelik_kuyrugu.c src/graf.c src/trie.c src/bst.c src/islem_yigiti.c src/teslimat_kuyrugu.c src/siralama.c src/dosya_islemleri.c src/sistem.c tests/test_birim.c tests/bellek_izleyici.c -o test_bellek.exe -lm

3. CALISTIRMA
-------------
  ./kargo_gui.exe       (Onerilen: 6 sekmeli Win32 Grafik Kullanici Arayuzu)
  ./kargo_sistemi.exe   (Menu tabanli konsol uygulamasi)
  ./test_birim.exe      (Otomatik 8/8 birim testleri)
  ./test_bellek.exe     (Dinamik bellek sizintisi dogrulamasi: 0 bayt sizinti)
  (Opsiyonel konsol ozel veri dosyasi: ./kargo_sistemi.exe veri/rotalar.csv veri/kargolar_ornek30.csv)

4. BOLUM 3 ZORUNLU GEREKSINIMLER & BOLUM 7 EK PUAN CALISMALARI
--------------------------------------------------------------
1. Bagli Liste (bagli_liste.h/.c): Basa/sona/araya ekleme, silme, arama, listeleme
2. Yigit & Kuyruk:
   * IslemYigiti (islem_yigiti.h/.c): Ekle/Sil/Dagitima Cikar islemlerinde Geri Al (Undo)
   * TeslimatKuyrugu (teslimat_kuyrugu.h/.c): FIFO teslimat araci kuyrugu (enqueue/dequeue/peek)
3. Agac - BST (bst.h/.c): Agirlik indeksli Ikili Arama Agaci; yaprak/tek/iki cocuk silme,
   inorder/preorder/postorder dolasma ve [min, max] kg aralik sorgusu
4. Hash Tablosu (>0.75 dinamik rehash) + Min-Heap Oncelik Kuyrugu
5. Graf (graf.h/.c): Komsuluk listesi + BFS, DFS dolasma + Dijkstra en kisa yol + Kruskal/Prim MST
6. Siralama & Ikili Arama (siralama.h/.c): InsertionSort, QuickSort, MergeSort, HeapSort
   ve sirali dizide O(log n) Ikili Arama (Binary Search) + 1k/10k/100k olcumleri
7. Dosya I/O (dosya_islemleri.h/.c): Acilista CSV okuma (eksik dosya korumali) ve cikista kaydetme
- Ek olarak OOP/VTable (Standart/Ekspres/Kirilabilir) + IRaporlanabilir arayuzu,
  Bolum 7 Win32 GUI (kargo_gui.exe) + LCRS Trie + 4 siralama + 0 bayt bellek sizintisi + Git

5. DEMO VIDEO BAGLANTISI (FINAL TESLIMI)
----------------------------------------
Demo Video Linki: [Final teslimi sirasinda 5-8 dk video baglantisi buraya eklenecektir]
====================================================================
