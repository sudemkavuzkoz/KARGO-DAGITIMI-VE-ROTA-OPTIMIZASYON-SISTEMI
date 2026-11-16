# T.C. İstanbul Rumeli Üniversitesi — BLG203 Veri Yapıları Ara Raporu

| Bilgi | Açıklama |
| :--- | :--- |
| Öğrenci Adı Soyadı | Sudem Kavuzkoz |
| Öğrenci Numarası | 241201023 (Bireysel Çalışma) |
| Ders | BLG203 - Veri Yapıları (2026–2027 Güz Dönemi) |
| Proje Konusu | Kargo Dağıtım ve Rota Optimizasyon Sistemi |
| Programlama Dili | C Programlama Dili (ISO C99 — Hazır veri yapısı veya STL kullanılmamıştır) |
| Ara Rapor Teslim Tarihi | 16/11/2026 Pazartesi — Saat 17.00 |

---

## 1. Problem Tanımı

Kargo dağıtım süreçlerinde gönderi sayısı arttıkça takip numarası üzerinden kayıt aramak, acil gönderileri bekletmeden öncelik sırasına göre dağıtıma çıkarmak ve şehirler arasındaki mesafe bilgilerini yönetmek sabit boyutlu diziler veya doğrusal arama yöntemleriyle verimli şekilde yapılamamaktadır. Bu projede söz konusu kargo yönetim ve rota planlama sürecini modelleyen menü tabanlı bir C konsol uygulaması geliştirilmektedir.

Ara rapor aşaması için programın çekirdeğini oluşturan veri yapıları işaretçiler ve dinamik bellek yönetimi (malloc, calloc, realloc, free) ile sıfırdan yazılmıştır. Mevcut ilk sürümde tüm veri yapılarının temel ekleme, silme ve arama işlemleri çalışmakta; ayrıca Bölüm 3 teknik gereksinimleri kapsamında soyut sınıf, kalıtım, çok biçimlilik, arayüz, başlangıç CSV okuma ve başlangıç UML sınıf diyagramı ile Bölüm 7 ek puan hedeflerine yönelik Min-Heap / Hash görselleştirme ve Git sürüm takibi yer almaktadır.

---

## 2. Kullanılacak Veri Yapılarının Listesi ve Projedeki Görevleri

Projede seçilen her veri yapısı sistemde gerçek bir görevi yerine getirmek üzere tasarlanmıştır. Kargo nesneleri bellekte yalnızca bir defa ayrılıp çift yönlü bağlı listede tutulmakta; hash tablosu ve öncelik kuyruğu aynı kargo adreslerini işaret ederek gereksiz veri kopyalamasını önlemektedir. Bir kargo silindiğinde önce hash tablosu ve yığından çıkarılmakta, ardından bağlı listeden silinerek ayrılan bellek program kapanışına kadar sızıntısız şekilde serbest bırakılmaktadır.

| Veri Yapısı | Projedeki Görevi | İlk Sürümdeki İşlemler | Sonraki Aşama (Final) |
| :--- | :--- | :--- | :--- |
| Çift Yönlü Bağlı Liste<br>(bagli_liste.h / .c) | Sistemdeki tüm kargoları dinamik olarak tutar ve duruma göre listeler. | Sona ekleme O(1), takip no ile arama O(n), silme O(n), durum filtreleme | 1.000–100.000 kayıt ile süre ölçümleri |
| Hash Tablosu<br>(hash_tablosu.h / .c) | Takip numarasına (TRK...) göre ortalama O(1) sürede kargo bulur. | DJB2 hash, ekleme, arama, silme, zincirleme çözümü ve kova görselleştirme | Doluluk > 0.75 için otomatik rehashing |
| Min-Heap Öncelik Kuyruğu<br>(oncelik_kuyrugu.h / .c) | Acil, yüksek ve normal öncelikli kargoları dağıtım sırasına sokar. | Ekleme O(log n), tepe okuma O(1), çıkarma O(log n), arama, silme, ağaç çizimi | Çıkarılan kargoya en kısa rota atama |
| Ağırlıklı Graf<br>(graf.h / .c) | Şehir düğümlerini ve mesafe kenarlarını komşuluk listesiyle tutar. | Şehir ekleme/arama/silme, rota ekleme/arama/silme, ağı yazdırma | Dijkstra en kısa yol ve MST (Prim/Kruskal) |

---

## 3. Bölüm 3 Teknik Gereksinimlerinin Ara Sürüm Durumu

Final aşamasında ek puan kapsamında alıcı ve şehir adına göre hızlı önek araması için Trie / AVL ağacı da eklenecektir. Bölüm 3 kapsamındaki zorunlu teknik gereksinimlerin mevcut ara sürüm kodundaki karşılıkları ve ilerleme durumları aşağıda özetlenmiştir:

| # | Gereksinim | Projedeki Gerçek Uygulama | Ara Sürüm Durumu |
| :--- | :--- | :--- | :--- |
| 1 | Kalıtım<br>(super + override) | kargo.h / kargo.c: StandartKargo ve EkspresKargo ilk üye olarak Kargo base; taşır; kurucularında kargo_base_init (super) çağırır ve ucret_hesapla, teslim_suresi_hesapla, tip_adi_getir, ozel_bilgi_yazdir, yok_et metotlarını ezer. | Tamamlandı (Aktif) |
| 2 | Çok Biçimlilik<br>(Polymorphism) | bagli_liste.h / sistem.c: Veri yapıları üst sınıf türünden Kargo* tutar; kargo_ucret_hesapla ve kargo_teslim_suresi_hesapla çağrıları çalışma zamanında alt türe göre farklı sonuç verir. | Tamamlandı (Aktif) |
| 3 | Soyut Sınıf<br>(Abstract Class) | kargo.h / kargo.c: Kargo doğrudan oluşturulamaz (yalnızca alt sınıflar kargo_base_init çağırır) ve KargoVTable içinde soyut metotlar tanımlar. | Tamamlandı (Aktif) |
| 4 | Arayüz<br>(Interface) | arayuz.h / arayuz.c: IRaporlanabilir arayüzü hem Kargo hiyerarşisi hem de SehirGrafi (graf.c) tarafından uygulanır. | Tamamlandı (Aktif) |
| 5 | Dosya Okuma /<br>Yazma | dosya_islemleri.c: Açılışta veri/rotalar.csv ve veri/kargolar.csv okunur; dosya bulunamazsa program çökmeden anlamlı uyarı verir. Kapanışta güncel CSV yazma Final planındadır. | Okuma + Hata Koruması Aktif<br>(Yazma Final planında) |
| 6 | UML Sınıf<br>Diyagramı | docs/uml_sinif_diyagrami.puml: Tüm yapılar, alanlar, metotlar, erişim belirleyicileri (+, -, #) ve ilişkiler ara sürüm koduyla uyumlu çizilmiştir (Final koduyla güncellenecektir). | Tamamlandı (Aktif) |

---

## 4. İlk Sürüm Test, Görselleştirme ve Çalışma Çıktıları

Program GCC 16.2.0 derleyicisiyle -std=c99 -Wall -Wextra -Werror -pedantic -O2 bayrakları kullanılarak hatasız derlenmiştir. Oluşturulan test_birim.c dosyası 5 test paketinin tamamını geçmiştir. Aşağıda otomatik birim testi ile Hash zincirleme ve Min-Heap ağaç görselleştirmesini de içeren örnek konsol çalışma çıktısı yer almaktadır:

```text
============================================================
  BLG203 KARGO DAGITIM SISTEMI (ARA SURUM v0.5) TESTLERI
============================================================
[TEST] Soyut Sinif, Kalitim, Polimorfizm ve IRaporlanabilir Arayuzu ... BASARILI
[TEST] Cift Yonlu Bagli Liste (Ekleme, Arama, Silme) ... BASARILI
[TEST] Hash Tablosu (Ekleme, Cakisma Zincirleme, Arama, Silme) ... BASARILI
[TEST] Min-Heap Oncelikli Kuyruk (Ekleme, Peek, Cikarim, Arama, Silme) ... BASARILI
[TEST] Graf Temel Islemleri (Ekleme/Arama/Silme) ve Baslangic CSV Okuma ... [UYARI] 'veri/olmayan_rota.csv' rota dosyasi bulunamadi. Bos dagitim agi ile devam ediliyor.
[UYARI] 'veri/olmayan_kargo.csv' kargo dosyasi bulunamadi. Bos kargo listesi ile devam ediliyor.
BASARILI
------------------------------------------------------------
TUM TESTLER BASARIYLA TAMAMLANDI (5/5 test paketi gecti).
============================================================
```

```text
[ARA SURUM v0.5 BASLATILDI] Sehirler: 11 | Rotalar: 16 | Kargolar: 30

============================================================
   KARGO DAGITIM VE ROTA OPTIMIZASYON SISTEMI (ARA SURUM)
============================================================
  1. Yeni Kargo Ekle (Standart / Ekspres)
  2. Kargo Ara (Takip No - Hash Tablosu O(1))
  3. Kargo Sil
  4. Kargolari Listele
  5. Oncelikli Kargo Kuyrugu (Min-Heap)
  6. Sehir ve Rota Ag Yonetimi (Graf)
  7. En Kisa Rota Hesapla (Dijkstra)       [Final Asamasi]
  8. Siralama & Performans Testi (1k-100k)  [Final Asamasi]
  9. Veri Yapisi Istatistikleri ve Rapor (IRaporlanabilir)
  0. Cikis (Tum Bellegi Temizle)
------------------------------------------------------------
Seciminiz: 
=== ARA SURUM ISTATISTIKLERI VE POLIMORFIK RAPOR ===
  [Dagitim Agi] Sehir (Dugum): 11 | Baglanti (Kenar): 32
  [Hash Tablosu] Kapasite (Kova): 101 | Kayit: 30 | Doluluk: 0.297
                 Dolu Kova: 30 | Toplam Cakisma: 0 | Maks Zincir: 1
  [Min-Heap Kuyruk] Bekleyen Oncelikli Kargo: 22 (Kapasite: 32)
  [Bagli Liste]     Toplam Kargo Kaydi     : 30
  [Polimorfik Dagilim] Standart: 17 | Ekspres: 13 | Toplam Tutar: 10195.56 TL

=== HASH TABLOSU ZINCIRLEME GORUNUMU (Ilk 5 Dolu Kova) ===
  Kova[019] -> [TRK10030] -> NULL
  Kova[022] -> [TRK10001] -> NULL
  Kova[023] -> [TRK10002] -> NULL
  Kova[024] -> [TRK10003] -> NULL
  Kova[025] -> [TRK10004] -> NULL

=== MIN-HEAP AGAC GORSELLESTIRME (Ilk 3 Seviye) ===
[Kok] TRK10001 (Acil (1) | Ekspres Kargo)
  |-- [Sol] TRK10013 (Acil (1) | Ekspres Kargo)
  |   |-- [Sol] TRK10023 (Acil (1) | Ekspres Kargo)
  |   `-- [Sag] TRK10027 (Acil (1) | Ekspres Kargo)
  `-- [Sag] TRK10003 (Acil (1) | Ekspres Kargo)
      |-- [Sol] TRK10008 (Acil (1) | Ekspres Kargo)
      `-- [Sag] TRK10020 (Acil (1) | Ekspres Kargo)

============================================================
Seciminiz: 
--- KARGO ARAMA (HASH TABLOSU O(1)) ---
Aranacak Takip No: ------------------------------------------------------------
  Takip No        : TRK10001 (Ekspres Kargo)
  Gonderici->Alici: Ahmet Yilmaz -> Ayse Kaya
  Rota            : Istanbul -> Ankara (450.0 km)
  Agirlik         : 4.50 kg | Oncelik: Acil (1)
  Durum           : Beklemede
  Hiz Katsayisi   : 2.00x | Max Garanti: 12 saat
  Hesaplanan Ucret: 507.00 TL | Tahmini Sure: 5 saat
------------------------------------------------------------

============================================================
Seciminiz: 
--- ONCELIKLI KARGO KUYRUGU (MIN-HEAP) ---
1. En Oncelikli Kargoyu Gor (Peek)
2. En Oncelikli Kargoyu Dagitima Cikar (Extract-Min)
3. Kuyruktaki Kargolari Goruntule
4. Takip No ile Kuyrukta Ara
5. Min-Heap Agacini Ekrana Ciz (Gorsellestirme)
0. Ana Menuye Don
Seciminiz: [MIN-HEAP TEPE ELEMANI]
------------------------------------------------------------
  Takip No        : TRK10001 (Ekspres Kargo)
  Gonderici->Alici: Ahmet Yilmaz -> Ayse Kaya
  Rota            : Istanbul -> Ankara (450.0 km)
  Agirlik         : 4.50 kg | Oncelik: Acil (1)
  Durum           : Beklemede
  Hiz Katsayisi   : 2.00x | Max Garanti: 12 saat
  Hesaplanan Ucret: 507.00 TL | Tahmini Sure: 5 saat
------------------------------------------------------------

Seciminiz: 
============================================================
Seciminiz: 
[BILGI] Dijkstra en kisa yol ve MST algoritmalari Final surumunde eklenecektir.

============================================================
Seciminiz: Program sonlandiriliyor. Tum dinamik bellek temizleniyor...
```

---

## 5. Kalan İşler ve İş Bölümü Planı

Proje bireysel çalışma olarak yürütülmektedir. Aşağıdaki tabloda ara teslim sonrası final teslimine (18/12/2026) kadar kalan tüm işler, Bölüm 7 ek puan çalışmaları ve Bölüm 10 teslim kontrol listesi adımları planlanmıştır:

| Tarih Aralığı | Yapılacak İşler ve Ek Puan Hedefleri | Sorumlu | Durum |
| :--- | :--- | :--- | :--- |
| 16/11/2026 | 4 temel veri yapısının ekleme/arama/silme işlemleri, OOP/Arayüz iskeleti, başlangıç CSV okuma, Min-Heap/Hash konsol görselleştirme, Git başlatma, başlangıç UML ve Ara Rapor | Sudem Kavuzkoz | Tamamlandı |
| 17/11 – 25/11 | Graf üzerinde Dijkstra en kısa yol ve MST (Prim/Kruskal) algoritmaları; KirilabilirKargo 3. alt sınıfı ve alıcı/şehir arama için Trie (veya AVL) yapısı (Bölüm 7 ek puan) | Sudem Kavuzkoz | Planlandı |
| 26/11 – 03/12 | İkiden fazla sıralama algoritması (QuickSort, MergeSort, HeapSort) karşılaştırması (ek puan), Hash rehashing ve kapanışta CSV kaydetme (Bölüm 3.5) | Sudem Kavuzkoz | Planlandı |
| 04/12 – 10/12 | En az 1.000 / 10.000 / 100.000 kayıtlı deneysel süre ölçümleri, performans grafikleri, düzenli Git commit geçmişi ve bellek sızıntısı aracı doğrulaması (ek puan) | Sudem Kavuzkoz | Planlandı |
| 11/12 – 18/12 | Bölüm 5 ve 10'a uygun Rapor.pdf (8–15 sayfa, sözde kod, karmaşıklık, iş bölümü, Yapay Zekâ Beyanı), Sunum.pptx, README.txt (5–8 dk video linki) ve final ZIP teslimi | Sudem Kavuzkoz | Planlandı |
| 22/12 – 23/12 | Lab B101'de 10 dakika proje sunumu ve 5 dakika soru-cevap canlı demo | Sudem Kavuzkoz | Planlandı |

---

## 6. Yapay Zekâ Kullanım Beyanı

Yönergenin 8. ve 10. bölümleri gereğince; bu ara sürüm aşamasında yapay zekâ araçlarından yalnızca C dilinde modüler mimari tasarımı (vtable/interface yapısı), derleyici uyarılarının giderilmesi, test senaryolarının kurgulanması ve ara rapor düzenlemesi konularında fikir ve hata ayıklama desteği alınmıştır. Tüm veri yapıları sıfırdan uygulanmış, derlenmiş ve birim testleriyle öğrenci tarafından doğrulanmıştır.

---

## Ek: Başlangıç UML Sınıf Diyagramı

![Başlangıç UML Sınıf Diyagramı](uml_sinif_diyagrami.png)
