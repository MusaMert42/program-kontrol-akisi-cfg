# Program Kontrol Akışı (Control Flow Graph - CFG) ve Statik Kod Analizi

Yüksek seviyeli programlama dillerinde yazılan mantıksal kararların ve döngülerin, derleme sonrasında işlemci (x86-64) seviyesinde nasıl temel bloklara ve koşullu atlama komutlarına dönüştüğünü **Ghidra** tersine mühendislik aracıyla görselleştiren ve doğrulayan statik kod analizi çalışmasıdır.

---

## İçindekiler

1. [Proje Özeti ve Temel Motivasyon](#1-proje-özeti-ve-temel-motivasyon)
2. [Kullanılan Teknolojiler ve Doğrulama Matrisi](#2-kullanılan-teknolojiler-ve-doğrulama-matrisi)
3. [Kod Tasarım Stratejisi ve Test Senaryoları](#3-kod-tasarım-stratejisi-ve-test-senaryoları)
4. [Adım Adım Uygulama ve Ghidra Analiz Süreci](#4-adım-adım-uygulama-ve-ghidra-analiz-süreci)
5. [Kontrol Akış Diyagramı (CFG) ve Blok Bazlı Teknik Çözümleme](#5-kontrol-akış-diyagramı-cfg-ve-blok-bazlı-teknik-çözümleme)
6. [Gerçek Dünya Kullanım Alanları ve Mühendislik Önemi](#6-gerçek-dünya-kullanım-alanları-ve-mühendislik-önemi)
7. [Sonuç, Sınırlılıklar ve Teknik Çıkarımlar](#7-sonuç-sınırlılıklar-ve-teknik-çıkarımlar)
8. [Depo Yapısı ve Yerel Çalıştırma](#8-depo-yapısı-ve-yerel-çalıştırma)

---

## 1. Proje Özeti ve Temel Motivasyon

Yazılım geliştirme sürecinde kaynak kod insanlar tarafından okunup anlaşılacak şekilde tasarlanır; ancak işlemci, kaynak koddaki `if`, `for`, `break` veya `switch` gibi soyut kavramları doğrudan tanımaz. Bir program derlendiğinde, derleyici bu yapıları parçalar, doğrusal çalışan komut dizilerini **Temel Bloklar (Basic Blocks)** halinde gruplar ve bloklar arasındaki geçişleri koşullu veya koşulsuz sıçrama (`JMP`, `JZ`, `JLE`, `JG`) talimatlarına dönüştürür. Ortaya çıkan bu yönlü çizgeye **Kontrol Akış Grafiği (Control Flow Graph - CFG)** adı verilir.

Bu çalışmanın temel amacı, yalnızca "çalışan kod yazmak" ile yetinmeyip, yazılan kodun derleyici tarafından nasıl yorumlandığını ve makine seviyesinde hangi yürütme yollarını ürettiğini kaynak koda bakmaksızın ikili (binary) dosya üzerinden okuyabilmektir. Bu kapsamda özel olarak kurgulanan bir C fonksiyonu derlenmiş, elde edilen Windows çalıştırılabilir dosyası (`PE x86-64`) Ghidra ortamında statik analize tabi tutulmuş ve üretilen 33 düğümlü kontrol akış diyagramı makine komutları düzeyinde doğrulanmıştır.

| Ödev / Araştırma Bileşeni | Uygulama Kapsamı |
| :--- | :--- |
| **Araştırma / Proje Başlığı** | Program Kontrol Akışı (Control Flow Graph - CFG) |
| **Yöntem ve Uygulama Adımları** | Kısa devre (`\|\|`), döngü (`for`), akış kesiciler (`continue`/`break`), kademeli karar (`if-else if-else`) ve çoklu seçim (`switch-case`) yapılarının C ile kodlanması, derlenmesi ve CFG çıkarımı |
| **Önerilen Araç / Kaynak** | GCC (MinGW-w64 UCRT64), Ghidra Reverse Engineering Suite |
| **Beklenen Somut Çıktı** | Temel bloklar, dallanma koşulları ve geri besleme oklarını içeren Kontrol Akış Diyagramları |
| **Değerlendirme Kriteri** | Beklenen davranışla yapısal karşılaştırma, statik analiz sınırlılıkları ve teknik çıkarımlar |

---

## 2. Kullanılan Teknolojiler ve Doğrulama Matrisi

Analizin tekrarlanabilir olması ve derleyici optimizasyonlarının kontrol akışını gizlememesi için kontrollü bir geliştirme ve tersine mühendislik ortamı oluşturulmuştur.

### Kullanılan Araç ve Teknolojiler

| Katman | Teknoloji / Araç | Sürüm / Yapılandırma | Projedeki Rolü |
| :--- | :--- | :--- | :--- |
| **Kaynak Dil** | C (C11/C17 Standardı) | Standart Kütüphane (`stdio.h`) | Koşullu dallanma ve döngü senaryolarının yapılandırılması |
| **Derleyici** | GCC (`x86_64-w64-mingw32`) | `15.2.0` (MSYS2 UCRT64) | Kaynak kodun 64-bit Windows PE formatına derlenmesi |
| **Derleme Bayrakları** | `-O0 -g` | Optimizasyon Kapalı + DWARF Sembolleri | Blok birleştirmeyi önleme ve yerel değişken izlenebilirliği |
| **Tersine Mühendislik** | Ghidra (NSA SRE) | `12.2` (Function Graph & Decompiler) | İkili dosyanın disassembling işlemi ve CFG görselleştirmesi |
| **Çalışma Zamanı** | Eclipse Temurin JDK | `25.0.13` (64-bit HotSpot VM) | Ghidra analiz motorunun çalıştırılması |
| **Hedef Mimari** | x86-64 (Little Endian) | Portable Executable (`PE32+`) | Makine komutları ve yığın (stack) çerçevesi analizi |

### Doğruluk ve Güvenilirlik Kanıtları

Elde edilen kontrol akış diyagramının rastgele bir görsel değil, kaynak kodun birebir makine karşılığı olduğu dört bağımsız katmanda doğrulanmıştır:

| Doğrulama Katmanı | Kontrol Yöntemi | Elde Edilen Kanıt |
| :--- | :--- | :--- |
| **1. Çalışma Zamanı (Runtime) Tutarlılığı** | `main()` içerisinden farklı yolları tetikleyen 3 uç senaryonun çalıştırılması | Sırasıyla `102` (normal akış), `-1` (erken çıkış) ve `-2` (döngü kırılması) çıktılarının hatasız üretilmesi |
| **2. Bellek ve Sembol Eşleşmesi** | Ghidra DWARF/Sembol ayrıştırıcısı ile yığın ofsetlerinin kontrolü | `komut_kodu`, `paket_boyutu`, `yetki_seviyesi`, `risk_puani`, `durum_kodu`, `gecersiz_adim` ve `katman` değişkenlerinin `[RBP + ofset]` adresleriyle birebir eşleşmesi |
| **3. Topolojik Düğüm Sayımı** | Ghidra Function Graph pencere başlığı ve blok geçişleri | `paket_denetle` (`0x140001450`) fonksiyonunun tam olarak **33 temel blok (vertex)** ve eksiksiz giriş-çıkış kenarlarıyla haritalanması |
| **4. Sabit Değer (Hexadecimal) Doğrulaması** | Assembly komutlarındaki sabitlerin C sabitleriyle karşılaştırılması | `-1` → `0xffffffff`, `-2` → `0xfffffffe`, `-99` → `0xffffff9d`, `300` → `0x12c`, `200` → `0xc8`, `100` → `0x64` değerlerinin birebir örtüşmesi |

---

## 3. Kod Tasarım Stratejisi ve Test Senaryoları

Sıradan bir aritmetik işlem yerine, gerçek bir gömülü sistem veya ağ güvenlik duvarının karar mekanizmasını simüle eden **Telemetri ve Erişim Paket Denetleyicisi** (`paket_denetle`) tasarlanmıştır. Asıl mantığın `main()` yerine ayrı bir fonksiyona alınmasının nedeni, standart C başlangıç/bitiş rutinlerinin (`__main`, `printf` çağrıları) grafiği kalabalıklaştırmasını önleyerek saf kontrol akışı topolojisini izole etmektir.

Fonksiyon içerisinde bilinçli olarak **5 farklı kontrol akışı mekanizması** bir araya getirilmiştir:

1. **Kısa Devre Değerlendirmesi (`||`) ve Erken Çıkış:** `paket_boyutu <= 0 || yetki_seviyesi < 1` ifadesiyle, ilk koşul sağlandığında ikinci koşulun işlemci tarafından hiç değerlendirilmeden atlandığını göstermek.
2. **Döngü (`for`) ve Geri Besleme Oku (Back-Edge):** `katman` değişkenini 1'den 5'e döndürerek yüksek seviyeli bir döngünün makine dilinde yukarı yönlü bir atlama okuna nasıl dönüştüğünü kanıtlamak.
3. **Döngü İçi Akış Kesiciler (`continue` ve `break`):** `katman == 3` durumunda mevcut iterasyonu atlayan `continue` ile `gecersiz_adim >= 2` durumunda döngüyü tamamen parçalayan `break` komutlarının grafikteki farklı sıçrama hedeflerini kıyaslamak.
4. **Kademeli Karar Merdiveni (`if - else if - else`):** `risk_puani` aralıklarına göre (`> 80`, `>= 40`, `else`) basamaklı karar yapısının tek bir birleşme bloğunda (merge block) nasıl toplandığını incelemek.
5. **Çok Yollu Seçim (`switch - case - default`):** `komut_kodu` değerine göre 5 farklı yürütme dalının ayrışmasını ve her `case` sonundaki `break` deyiminin `fall-through` davranışını nasıl engellediğini gözlemlemek.

### Test Senaryoları ve Tetiklenen Yollar

`main()` fonksiyonu içerisinden yapılan üç çağrı, diyagramdaki üç ana yürütme rotasını doğrular:

| Test Senaryosu | Çağrı Parametreleri `(komut, boyut, yetki, risk)` | İzlenen Kontrol Yolu | Beklenen ve Alınan Çıktı |
| :--- | :--- | :--- | :--- |
| **Senaryo 1: Normal Akış** | `paket_denetle(2, 64, 2, 25)` | Giriş geçerli → Döngü 5 tur döner (`katman=3` atlanır, 1 geçersiz adım oluşur) → `risk < 40` (`100`) → `case 2` (`+2`) | `102` |
| **Senaryo 2: Kısa Devre Erken Çıkış** | `paket_denetle(1, 0, 2, 10)` | İlk koşul (`paket_boyutu <= 0`) doğru → İkinci koşul ve döngü tamamen pas geçilir → Doğrudan epilogue bloğu | `-1` |
| **Senaryo 3: Döngü Kesme (`break`)** | `paket_denetle(3, 15, 3, 85)` | `katman=1` (`16 % 4 == 0`, 1. hata) → `katman=5` (`20 % 4 == 0`, 2. hata) → `gecersiz_adim >= 2` → `break` ile erken çıkış | `-2` |

---

## 4. Adım Adım Uygulama ve Ghidra Analiz Süreci

Proje sıfırdan aşağıdaki dört aşamalı mühendislik iş akışıyla gerçekleştirilmiştir:

### Adım 1: Kaynak Kodun Derlenmesi
Derleyicinin ölü kod eleme (dead code elimination) veya döngü açma (loop unrolling) gibi optimizasyonlarla blok yapısını değiştirmemesi için `-O0` bayrağı, değişken isimlerinin yığın ofsetleriyle eşleştirilebilmesi için `-g` bayrağı kullanılmıştır:

```bash
gcc -O0 -g src/kontrol_akisi.c -o kontrol_akisi.exe
.\kontrol_akisi.exe
```

### Adım 2: İkili Dosyanın Ghidra Projesine Aktarılması
Ghidra `12.2` üzerinde yeni bir **Non-Shared Project** oluşturulmuş ve `kontrol_akisi.exe` dosyası içe aktarılmıştır. Ghidra'nın dosya başlığı (PE Header) ayrıştırıcısı dosyayı `x86:LE:64:default` mimarisi ve `Portable Executable (PE)` formatı olarak tanımıştır.

### Adım 3: Otomatik Analiz ve Sembol Çözümleme
Dosya **CodeBrowser** aracında açılarak varsayılan analizleyiciler (DWARF, Function Start Search, Reference, Stack Analizi) çalıştırılmıştır. Analiz sonucunda **Symbol Tree → Functions** ağacında `paket_denetle` fonksiyonu `0x140001450` başlangıç adresinde tespit edilmiştir.

### Adım 4: Function Graph (CFG) Çıkarımı
`paket_denetle` fonksiyonu seçiliyken **Window → Function Graph** görünümü açılmış; Ghidra'nın renklendirme standardına göre **yeşil oklar** koşullu atlama gerçekleştiğini (`True`), **kırmızı oklar** koşulun sağlanmayıp bir sonraki komuta düşüldüğünü (`False`), **mavi oklar** ise koşulsuz atlamaları (`JMP`) temsil edecek şekilde 33 blokluk diyagram elde edilmiştir.

---

## 5. Kontrol Akış Diyagramı (CFG) ve Blok Bazlı Teknik Çözümleme

### Genel Kontrol Akış Topolojisi (33 Temel Blok)

Aşağıdaki diyagram, `paket_denetle` fonksiyonunun giriş bloğundan (`0x140001450`) çıkış bloğuna (`0x14000153f`) kadar uzanan tüm karar düğümlerini ve geri besleme döngüsünü bütünsel olarak göstermektedir:

![Genel Kontrol Akış Diyagramı](images/cfg_genel.png)

---

### Şekil 1: Fonksiyon Girişi (Prologue), Kısa Devre Değerlendirmesi (`||`) ve Döngü Başlangıcı

![Şekil 1 - Giriş ve Döngü Başlangıcı](images/cfg_1_giris_dongu.png)

* **Yığın (Stack) Çerçevesi ve Değişken Yerleşimi (`140001450`):** Fonksiyon girişinde `PUSH RBP`, `MOV RBP, RSP` ve `SUB RSP, 0x10` komutlarıyla yığın çerçevesi oluşturulmakta; dışarıdan alınan 4 parametre (`komut_kodu`, `paket_boyutu`, `yetki_seviyesi`, `risk_puani`) ile yerel değişkenler (`durum_kodu`, `gecersiz_adim`, `katman`) `RBP` taban işaretçisine göre bellek ofsetlerine yerleştirilmektedir.
* **Kısa Devre Değerlendirmesi (`140001450` → `14000147a`):** Kaynak koddaki tek satırlık `if (paket_boyutu <= 0 || yetki_seviyesi < 1)` koşulu, makine seviyesinde iki ayrı karar bloğuna ayrılmıştır. İlk blokta `CMP` ve `JLE LAB_140001480` komutlarıyla `paket_boyutu <= 0` şartı sınanır; koşul doğruysa (yeşil ok) ikinci koşula hiç bakılmadan doğrudan erken çıkış bloğuna atlanır. İlk koşul sağlanmazsa (kırmızı ok) akış `14000147a` bloğuna geçerek `yetki_seviyesi` kontrolünü gerçekleştirir.
* **Döngü Başlatma ve Giriş Kontrolü (`14000148a` → `1400014c0`):** Giriş doğrulamalarını geçen akış `14000148a` bloğunda `katman = 1` atamasını yapar ve koşulsuz atlama (`JMP LAB_1400014c0`) ile döngü koşul bloğuna geçer. `1400014c0` bloğunda `katman <= 5` (`CMP` + `JLE`) kontrolü yapılır ve sağ taraftan gelen kalın kırmızı geri besleme okunun (`While Loop`) doğrudan bu bloğa bağlandığı görülür.
* **Derleyici Mod Optimizasyonu (`140001499`):** Kaynak koddaki `(paket_boyutu + katman) % 4 == 0` işlemi için derleyici maliyetli bir bölme (`IDIV`) komutu üretmek yerine, `ADD EAX, EDX` sonrasında `AND EAX, 0x3` ve `TEST EAX, EAX` komutlarıyla bit düzeyinde maskeleme (strength reduction) uygulayarak performans optimizasyonu yapmıştır.

---

### Şekil 2: Döngü Kesiciler (`continue`, `break`), Geri Besleme Oku ve Karar Merdiveni

![Şekil 2 - Döngü Kesiciler ve Karar Merdiveni](images/cfg_2_dongu_karar.png)

* **`continue` ve `break` Dallanmaları (`1400014bb` ve `1400014b2`):** `katman == 3` koşulu sağlandığında akış ara işlemleri atlayarak doğrudan `1400014bb` (`NOP`) bloğuna düşer ve buradan sayaç artırma bloğuna (`1400014bc`) bağlanır. Buna karşılık `gecersiz_adim >= 2` (`1400014ac`) eşiği aşıldığında kırmızı ok `1400014b2` bloğuna yönelir; burada `durum_kodu` değişkenine `0xfffffffe` (`-2`) atanır ve koşulsuz `JMP LAB_1400014c6` komutuyla döngü tamamen kırılarak dışarı çıkılır.
* **Geri Besleme Oku (`1400014bc` → `1400014c0`):** Döngü gövdesini normal tamamlayan akış `1400014bc` bloğunda `ADD dword ptr [RBP + katman], 0x1` ile sayacı artırır ve yukarı yönlü geri besleme oku üzerinden tekrar koşul bloğuna döner.
* **Döngü Sonrası Erken Çıkış Kontrolü (`1400014c6` → `1400014cc`):** Döngüden çıkıldığında `durum_kodu == -2` (`0xfffffffe`) kontrolü yapılır; döngü hata eşiği nedeniyle kırılmışsa `1400014cc` bloğu üzerinden dönüş değeri `EAX` yazmacına yüklenir ve `JMP LAB_14000153f` ile doğrudan fonksiyon sonuna atlanır.
* **Kademeli Karar Merdiveni (`1400014d1` – `1400014ef`):** `if - else if - else` bloğu, birbirini takip eden üç basamaklı bir karar merdiveni oluşturur. `risk_puani > 80` (`0x50`) durumunda `0x12c` (`300`), `risk_puani >= 40` (`0x27` sınırıyla `JLE`) durumunda `0xc8` (`200`), `else` dalında ise `0x64` (`100`) değeri `durum_kodu` değişkenine atanır ve tüm dallar ortak `LAB_1400014f6` bloğunda birleşir.

---

### Şekil 3: Çok Yollu Seçim (`switch-case`) Yapısının Karar Ağacına Dönüşümü

![Şekil 3 - Switch-Case Dallanmaları](images/cfg_3_switch_case.png)

* **Sıçrama Tablosu Yerine Koşullu Karar Ağacı (`1400014f6` – `14000151a`):** Ardışık 4 `case` (`1, 2, 3, 4`) bulunmasına rağmen, dal sayısının derleyici eşik değerinin altında kalması nedeniyle GCC dolaylı bir sıçrama tablosu (jump table) yerine `CMP` ve `JZ`/`JG` komutlarından oluşan kademeli bir karşılaştırma ağacı üretmiştir.
* **Sınır Kontrolleri ve Dal Eşleşmeleri:** Akış sırasıyla `komut_kodu == 2` (`1400014f6`), üst sınır `> 4` (`1400014fc`), `komut_kodu == 1` (`140001502`), alt sınır kontrolü (`140001508`), `komut_kodu == 3` (`14000150e`) ve `komut_kodu == 4` (`140001514`) sınamalarını yapar. Eşleşme sağlandığında yeşil oklar ilgili işlem bloklarına (`140001528`, `14000152e`, `14000151c`, `140001522`) yönelir.
* **`default` Dalı ve Kesme (`break`) Davranışı:** Hiçbir `case` etiketiyle eşleşmeyen girdiler `140001534` bloğuna yönlendirilerek `durum_kodu = -99` (`0xffffff9d`) ataması yapılır. Her `case` bloğunun sonundaki `JMP LAB_14000153c` komutu, C dilindeki `break` deyiminin makine seviyesindeki karşılığı olup bir sonraki `case` bloğuna akışı (fall-through) engeller.

---

### Şekil 4: Akış Birleşme Noktası (Merge Block), Erken Çıkış ve Fonksiyon Bitişi (Epilogue)

![Şekil 4 - Birleşme ve Çıkış Blokları](images/cfg_4_cikis_epilogue.png)

* **Normal Akış Birleşme Bloğu (`14000153c`):** Tüm `switch-case` ve `default` dalları `14000153c` bloğunda birleşir. Burada hesaplanan `durum_kodu` değeri x86-64 çağrı kuralına (calling convention) uygun olarak dönüş yazmacı olan `EAX`'e (`MOV EAX, dword ptr [RBP + durum_kodu]`) aktarılır.
* **Erken Çıkış Bloğu (`140001480`):** Fonksiyonun en başındaki kısa devre giriş doğrulamasından başarısız dönen iki yol doğrudan bu bloğa bağlanır. `MOV EAX, 0xffffffff` komutuyla dönüş değeri `-1` olarak ayarlanır ve `JMP LAB_14000153f` ile bitiş bloğuna geçilir.
* **Tekil Fonksiyon Çıkışı / Epilogue (`14000153f`):** Kaynak kodda üç farklı `return` satırı (`-1`, `-2` ve `durum_kodu`) bulunmasına rağmen derleyici, yığın temizliğini (`ADD RSP, 0x10`, `POP RBP`) ve dönüş komutunu (`RET`) tek bir epilogue bloğunda merkezileştirerek kod tekrarını önlemiştir.

---

## 6. Gerçek Dünya Kullanım Alanları ve Mühendislik Önemi

Kontrol akış grafiği (CFG) analizi, yalnızca akademik bir derleyici teorisi konusu değil; modern yazılım güvenliği ve sistem mühendisliğinin temel yapı taşlarından biridir:

* **Zararlı Yazılım Analizi (Malware Analysis) ve Tersine Mühendislik:** Kaynak kodu bulunmayan şüpheli bir ikili dosya çalıştırılmadan önce statik olarak incelenir. Zararlı yazılımların sanal makine/debugger tespiti yaparak kendini kapattığı "anti-analiz" tuzakları veya belirli bir tarihte/komutta tetiklenen gizli arka kapılar (backdoor), ana akıştan kopuk duran erken çıkış blokları ve izole alt graflar üzerinden tespit edilir.
* **Güvenlik Açığı Denetimi ve Kritik Sistem Doğrulaması:** Savunma sanayii, havacılık ve gömülü sistemlerde dışarıdan tedarik edilen üçüncü parti kütüphanelerin (firmware/binary) denetiminde CFG kullanılır. Dışarıdan gelen kontrolsüz bir girdinin hiçbir doğrulama bloğundan geçmeden doğrudan kritik bir bellek veya sistem çağrısı bloğuna bağlanıp bağlanmadığı (taint/reachability analysis) bu grafikler üzerinden doğrulanır.
* **Derleyici ve Performans Optimizasyonu:** Yüksek frekanslı veri işleyen ağ ve gerçek zamanlı sistemlerde, işlemcinin dallanma öngörüsü (branch prediction) maliyetlerini düşürmek için sıcak döngülerin (hot loops) blok topolojisi incelenir. Gereksiz dallanmaların azaltılması ve sık çalışan yolların doğrusal hale getirilmesi doğrudan CFG analiziyle gerçekleştirilir.
* **Yazılım Testi ve Kod Kapsamı (Code Coverage):** Güvenlik kritik yazılımlarda (örneğin DO-178C standardı kapsamında) her bir koşul dalının ve temel bloğun test senaryoları tarafından en az bir kez ziyaret edildiğini (Branch / MC-DC Coverage) matematiksel olarak kanıtlamak için kontrol akış grafikleri temel alınır.

---

## 7. Sonuç, Sınırlılıklar ve Teknik Çıkarımlar

### 1. Bulguların Beklenen Davranışla Karşılaştırılması
Elde edilen 33 düğümlü kontrol akış diyagramı, kaynak koddaki mantıksal yapıyla yapısal olarak örtüşmektedir. `for` döngüsünün yukarı yönlü bir geri besleme oku (`1400014bc` → `1400014c0`) oluşturması, `continue` ve `break` ifadelerinin döngü içi normal akışı keserek farklı hedeflere sıçraması ve `if-else if` basamaklarının ortak bir birleşme bloğunda toplanması beklenen davranışı doğrulamaktadır. Bununla birlikte, `-O0` optimizasyon seviyesinde derlenmesine rağmen `% 4` işleminin `AND EAX, 0x3` bit maskesine dönüştürülmesi ve 4 dallı `switch` yapısının sıçrama tablosu yerine koşullu karşılaştırma zinciri olarak üretilmesi, derleyicinin düşük seviyede kendi karar mekanizmalarını devreye soktuğunu göstermiştir.

### 2. Yöntem ve Aracın Sınırlılıkları
* **Statik Analiz Sınırı:** Ghidra yalnızca ikili (binary) dosya üzerindeki olası tüm yürütme yollarını statik olarak haritalandırır; çalışma zamanındaki (runtime) gerçek bellek durumlarını, dinamik girdileri veya dolaylı işaretçi (function pointer) hedeflerini doğrudan çalıştırarak gözlemleyemez.
* **Derleyici Optimizasyonu ve Sembol Bağımlılığı:** Analiz `-O0` ve `-g` bayraklarıyla yapıldığı için değişken isimleri ve blok sınırları net okunabilmiştir. Ancak yüksek optimizasyon seviyelerinde (`-O2`, `-O3`) döngü açma (loop unrolling) veya blok birleştirme teknikleri uygulanacağından ve sembol tablosu silinmiş (`strip`) dosyalarda değişken adları kaybolacağından diyagramın kaynak kodla birebir eşleştirilmesi zorlaşır.
* **Kod Karartma (Obfuscation) Etkisi:** Gerçek dünya zararlı yazılımlarında kullanılan kontrol akışı düzleştirme (Control Flow Flattening) gibi teknikler, tüm blokları tek bir dev `switch` döngüsü içine hapsederek statik CFG okunabilirliğini kasıtlı olarak zorlaştırabilir.

### 3. Teknik Çıkarımlar
* **Yüksek Seviyeli Kontrol Yapılarının İndirgenmesi:** C dilindeki `for`, `if-else`, `continue`, `break` ve `switch` gibi soyut kontrol yapıları makine seviyesinde ayrı kavramlar olarak bulunmaz; tamamı temel bloklar (basic blocks) arasındaki koşullu (`JZ`, `JLE`, `JG`) ve koşulsuz (`JMP`) atlama komutlarına indirgenir.
* **Tekil Çıkış ve Güvenlik Denetimi:** Kaynak kodda birden fazla erken çıkış (`return`) noktası yazılmış olsa bile derleyici, bellek çerçevesini güvenli biçimde kapatmak için tüm yolları tek bir epilogue bloğunda toplar; kontrol akış grafikleri ise programdaki erken kaçış yollarını ve ulaşılması zor dalları kaynak koda ihtiyaç duymadan tespit etmeyi sağlar.
* **Derleyici Davranışının Öngörülemezliği:** En düşük optimizasyon seviyesinde (`-O0`) dahi derleyiciler, hedef işlemci mimarisinin maliyet modeline göre mod alma gibi aritmetik işlemleri bit düzeyinde mantıksal işlemlere dönüştürerek makine kodunu şekillendirir.

---

## 8. Depo Yapısı ve Yerel Çalıştırma

```text
program-kontrol-akisi-cfg/
├── README.md                        # Proje dokümantasyonu ve CFG teknik analizi
├── src/
│   └── kontrol_akisi.c              # Analiz edilen C kaynak kodu
└── images/
    ├── cfg_genel.png                # 33 blokluk genel kontrol akış diyagramı
    ├── cfg_1_giris_dongu.png        # Prologue, kısa devre (||) ve döngü başlangıcı
    ├── cfg_2_dongu_karar.png        # continue/break, geri besleme oku ve karar merdiveni
    ├── cfg_3_switch_case.png        # switch-case karar ağacı ve default dalı
    └── cfg_4_cikis_epilogue.png     # Birleşme noktası, erken çıkış ve epilogue bloğu
```

Projeyi yerel ortamınızda derleyip çalıştırmak için:

```bash
git clone [https://github.com/](https://github.com/)<MusaMert42>/program-kontrol-akisi-cfg.git
cd program-kontrol-akisi-cfg
gcc -O0 -g src/kontrol_akisi.c -o kontrol_akisi.exe
./kontrol_akisi.exe
```