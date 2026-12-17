# BLG203 Veri Yapıları — Dönem Projesi Final Rapor Taslağı

> **Not:** Bu belge bölüm başlıklarını ve teknik içeriği yapılandırılmış Markdown taslağı olarak sunar; biçimlendirilmiş PDF çıktısı proje kökündeki `Rapor.pdf` dosyasıdır.

## 1. Kapak
- **Üniversite / Bölüm:** T.C. İstanbul Rumeli Üniversitesi — Bilgisayar Mühendisliği Bölümü
- **Ders Adı:** BLG203 Veri Yapıları (2026–2027 Güz Dönemi)
- **Proje Adı:** Kargo Dağıtım ve Rota Optimizasyon Sistemi
- **Grup No / Çalışma Şekli:** Bireysel Çalışma (Tek Kişilik Grup)
- **Üye Bilgileri:** Sudem Kavuzkoz (241201023)
- **Teslim Tarihi:** 18/12/2026 Cuma — Saat 17.00 (Sunum: 22/12/2026 Lab B101)

## 2. Problem Tanımı
Kargo dağıtım ağlarında binlerce gönderi arasından takip numarasına göre milisaniyeler içinde arama yapmak, alıcı/şehir önekine göre filtrelemek, ağırlık aralığına göre sorgulamak, acil/ekspres/kırılabilir kargoları öncelik sırasıyla dağıtıma çıkarıp FIFO teslimat kuyruğundan teslim etmek, hatalı işlemleri geri alabilmek (Undo) ve şehirler arası en kısa rota ile minimum maliyetli dağıtım omurgasını (MST) hesaplamak gerekmektedir.

Tüm veri yapıları ve algoritmalar **ISO C99 (`-std=c99 -Wall -Wextra -Werror -pedantic -O2`)** ile, hiçbir hazır koleksiyon/STL kütüphanesi kullanılmadan sıfırdan `struct` ve işaretçilerle yazılmıştır.

## 3. Veri Yapısı Tasarımı
Tüm sistemde **Tek Bellek Tahsisli İşaretçi Paylaşımı** uygulanır: her `Kargo*` nesnesi heap'te bir kez ayrılır (`BagliListe` ana sahip), diğer yapılar yalnızca adres paylaşır.

1. **Çift Yönlü Bağlı Liste (`bagli_liste.h/.c`):**
   - Şema: `ListeDugum { Kargo *veri; ListeDugum *onceki; ListeDugum *sonraki; }`
   - Neden seçildi: Baş/son işaretçileriyle başa ve sona $O(1)$, ortaya/indekse araya $O(n)$ ekleme; dinamik büyüme ve doğrudan düğüm koparma (dizi kopyalama maliyetinden kaçınmak için).
2. **İşlem Yığıtı — Stack (`islem_yigiti.h/.c`):**
   - Şema: `IslemYigiti { IslemKaydi *dizi; size_t boyut, kapasite, azami_boyut; }` (`ISLEM_EKLE`, `ISLEM_SIL`, `ISLEM_DAGITIMA_CIKAR`)
   - Neden seçildi: Son yapılan ekleme/silme/dağıtım işlemini tersine çevirmek (LIFO Undo) için $O(1)$ `push/pop/peek` sağlar ve silinen kargoların sahipliğini güvenle korur.
3. **Teslimat Kuyruğu — FIFO (`teslimat_kuyrugu.h/.c`):**
   - Şema: `TeslimatKuyrugu { KuyrukDugum *on, *arka; size_t boyut; }` -> `KuyrukDugum { Kargo *veri; KuyrukDugum *sonraki; }`
   - Neden seçildi: Dağıtıma çıkan kargoların geliş sırasıyla (FIFO) $O(1)$ `enqueue/dequeue/peek` ile teslim edilmesi için.
4. **İkili Arama Ağacı — BST (`bst.h/.c`):**
   - Şema: `BstDugum { Kargo *veri; BstDugum *sol, *sag; }` (bileşik anahtar: `(agirlik_kg, takip_no)`)
   - Neden seçildi: Eşit ağırlıklarda çakışmayı önleyerek $O(\log n)$ arama, aralık sorgusu ($O(h+k)$), 3 durumlu silme ve `inorder/preorder/postorder` çıktıları için.
5. **Hash Tablosu (`hash_tablosu.h/.c`):**
   - Şema: `Kova[i] -> HashDugum { Kargo *veri; HashDugum *sonraki; } -> NULL`
   - Neden seçildi: Bağlı listede $O(n)$ olan takip no aramasını DJB2 + ayrı zincirleme + doluluk > 0.75 asal rehashing ile ortalama $O(1)$'e indirmek için.
6. **Min-Heap Öncelik Kuyruğu (`oncelik_kuyrugu.h/.c`):**
   - Şema: `OncelikKuyrugu { Kargo **dizi; size_t boyut, kapasite; }` (`ebeveyn=(i-1)/2`, `sol=2i+1`, `sag=2i+2`)
   - Neden seçildi: Acil/Kırılabilir/Ekspres öncelik sıralamasında $O(1)$ tepe okuma ve $O(\log n)$ ekleme/çıkarma için.
7. **Ağırlıklı Graf (`graf.h/.c`):**
   - Şema: `SehirDugumu { int id; char ad[48]; Kenar *komsu_basi; SehirDugumu *sonraki; }` + `Kenar { SehirDugumu *hedef; double mesafe_km; Kenar *sonraki; }`
   - Neden seçildi: Komşuluk matrisinin $O(V^2)$ bellek tüketimi yerine seyrek şehir ağında $O(V+E)$ bellek kullanımı için.
8. **LCRS Trie Önek Ağacı (`trie.h/.c` — Ek Puan):**
   - Şema: `TrieDugum { char karakter; TrieDugum *ilk_cocuk, *sonraki_kardes; TrieKargoDugumu *kargolar; }`
   - Neden seçildi: 256 çocuk dizisi yerine bağlı çocuk/kardeş ile düşük bellekte Türkçe katlamalı $O(L)$ önek araması için.

## 4. Algoritmalar (Pseudocode ve Açıklamalar)
- **Hash Ekleme & Rehashing:** Yük oranı $> 0.75$ olduğunda sonraki asal boyuta taşınır (`hashYenidenBoyutlandir`).
- **Dijkstra & Kruskal/Prim MST:** Min-Heap tabanlı Dijkstra en kısa teslimat yolunu; Union-Find yol sıkıştırmalı Kruskal ile Prim ise minimum maliyetli dağıtım omurgasını (`2690.0 km`, `10` kenar) hesaplar.
- **Graf BFS & DFS:** BFS kuyruk ile seviye/aktarma sayısını (`seviye[]`), DFS açık yığıt (`yigit[]`) ile derinlik gezintisini üretir.
- **BST 3 Durumlu Silme:** Yaprak düğüm (doğrudan serbest), tek çocuk (çocuk yukarı), iki çocuk (sağ alt ağacın minimumu / inorder ardıl yerine konur).
- **QuickSort / MergeSort / HeapSort / InsertionSort & İkili Arama:** 5 kritere göre karşılaştırma ve taşıma sayaçlı sıralama ile sıralı dizide $O(\log n)$ İkili Arama (`siralama_ikili_arama_takip_no`).

## 5. Karmaşıklık Analizi
| Yapı / Algoritma | İşlem | Ortalama | En Kötü | Bellek |
| :--- | :--- | :--- | :--- | :--- |
| Bağlı Liste | Başa/Sona Ekle / Ara | $O(1)$ / $O(n)$ | $O(1)$ / $O(n)$ | $O(n)$ |
| Yığıt (Undo) | Push / Pop / Peek | $O(1)$ | $O(n)$ (kapasite artışı) | $O(n)$ |
| Kuyruk (FIFO) | Enqueue / Dequeue | $O(1)$ | $O(1)$ | $O(n)$ |
| İkili Arama Ağacı (BST) | Ekle / Ara / Sil | $O(\log n)$ | $O(n)$ | $O(n)$ |
| Hash Tablosu | Ekle / Ara / Sil | $O(1)$ (amortize) | $O(n)$ | $O(M+n)$ |
| Min-Heap | Peek / Ekle / Extract-Min | $O(1)$ / $O(\log n)$ | $O(\log n)$ | $O(n)$ |
| Graf BFS / DFS | Tüm ağ gezintisi | $O(V+E)$ | $O(V+E)$ | $O(V+E)$ |
| Dijkstra | En kısa yol | $O((V+E)\log V)$ | $O((V+E)\log V)$ | $O(V+E)$ |
| Kruskal / Prim MST | Omurga ağacı | $O(E\log E)$ / $O(V^2+E)$ | $O(E\log E)$ / $O(V^2+E)$ | $O(V+E)$ |
| İkili Arama | Sıralı dizide arama | $O(\log n)$ | $O(\log n)$ | $O(1)$ |
| Merge/Quick/HeapSort | Sıralama | $O(n\log n)$ | $O(n\log n)$ / $O(n^2)$ | $O(n)$ / $O(\log n)$ / $O(1)$ |
| InsertionSort | Sıralama | $O(n^2)$ | $O(n^2)$ | $O(1)$ |

## 6. Deneysel Sonuçlar (`veri/performans_sonuclari.csv`)
- **N = 1.000:** Insertion `3.907 ms`, Quick `0.662 ms`, Merge `0.467 ms`, Heap `0.706 ms` | Liste Arama(500) `16.036 ms`, İkili Arama(500) `0.362 ms`, Hash(500) `0.063 ms`.
- **N = 10.000:** Insertion `301.558 ms` (~77x artış), Quick `3.953 ms`, Merge `3.875 ms`, Heap `6.168 ms` | Liste `93.226 ms`, İkili Arama `0.335 ms`, Hash `0.064 ms`.
- **N = 100.000:** MergeSort `56.083 ms` (en hızlı / 1.536.712 karşılaştırma), QuickSort `61.332 ms` (en az taşıma / 1.272.222), HeapSort `104.568 ms` | Liste `1.628,486 ms` vs İkili Arama `0.749 ms` (~2.174x hızlı) vs Hash `0.163 ms` (~9.997x hızlı, `Rehash=11`, `Kova=222461`).
- Grafik çıktısı: `docs/performans_grafikleri.png` (logaritmik eksenli sıralama + arama grafiği).

## 7. Ekran Görüntüleri
`Rapor.pdf` Şekil 4a–4b ve Çıktı 1–2 bölümlerinde yer alan çıktılar:
1. `test_bellek.exe` (`8/8` birim testi + `19.917` blok / `0` bayt sızıntı raporu).
2. `kargo_gui.exe` Sekme 1 (Genel Bakış, Hash/Trie/BST/İkili Arama), Sekme 3 (Türkiye haritasında Dijkstra/MST/BFS/DFS), Sekme 4 (Min-Heap, LCRS Trie, Hash Kovaları ve Ağırlık BST çizimi), Sekme 5 (1k–100k performans grafikleri).
3. `kargo_sistemi.exe` konsol çıktıları (İstatistik, Hash/Heap/Trie/BST ağaçları, Dijkstra, Kruskal/Prim MST, CSV kayıt ve kapanış).

## 8. Karşılaşılan Sorunlar ve Çözümler
1. **C Dilinde OOP & Çok Biçimlilik:** `KargoVTable*` + ilk üye `Kargo base` hizalamasıyla soyut sınıf ve 3 alt sınıf kuruldu.
2. **UTF-8 BOM ve Türkçe Karakter Önek Arama:** `satir_sonu_temizle()` BOM temizliği + Trie içinde Türkçe harf katlama (`ş->s`, `ı->i`, `ç->c`).
3. **100k Min-Heap Ekleme Darboğazı:** Toplu yüklemeler için $O(\log n)$ `heap_ekle_hizli()`.
4. **size_t Alt Taşma Riski (QuickSort):** Hoare bölme sınırları ve küçük parçaya özyineleme ile $O(\log n)$ yığın derinliği.
5. **Kök / `/kaynak_kod` CSV Yol Uyumluluğu:** `veri_dosya_yolu_coz()` ile hem proje kökünden hem ZIP `/kaynak_kod` içinden `veri/` ve `../veri/` otomatik yükleme + eksik dosya uyarı koruması (CLI & GUI `MessageBoxW`).

## 9. Grup İçi İş Bölümü Tablosu ve Yapay Zekâ Kullanım Beyanı
- **İş Bölümü:** Proje bireysel çalışma kapsamında tamamen **Sudem Kavuzkoz (241201023)** tarafından geliştirilmiştir.
- **Yapay Zekâ Kullanım Beyanı:** Yönergenin 8. ve 10. bölümleri uyarınca yapay zekâ araçlarından yalnızca C dilinde vtable tasarım kalıbı, katı derleyici uyarılarının (`-Werror`) giderilmesi, kenar durum test senaryoları ve dokümantasyon/grafik düzenlemelerinde rehberlik desteği alınmıştır. Tüm kod ve bellek yönetimi C99 standartlarında sıfırdan derlenip `8/8` birim testi ve bellek izleyicisiyle doğrulanmıştır.

## 10. Kaynakça
1. Cormen, Leiserson, Rivest, Stein — *Introduction to Algorithms* (4th Ed., MIT Press, 2022)
2. Kernighan, Ritchie — *The C Programming Language* (2nd Ed., Prentice Hall, 1988)
3. Sedgewick — *Algorithms in C* (Parts 1–5, Addison-Wesley)
4. ISO/IEC 9899:1999 (ISO C99) & GNU GCC 16.2.0 Dokümantasyonu
5. T.C. İstanbul Rumeli Üniversitesi BLG203 Veri Yapıları Ders Notları ve Dönem Projesi Yönergesi
