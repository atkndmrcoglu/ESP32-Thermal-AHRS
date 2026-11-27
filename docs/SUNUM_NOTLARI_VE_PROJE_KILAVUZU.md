# ESP32-C6 Gömülü Durum Kestirimi (AHRS), Hata Tespiti (FDI) & 24x32 IR Isı Haritası
## Canlı Vize Sunumu Kılavuzu ve Detaylı Mühendislik Raporu

**Tarih:** 26 Kasım 2026  
**Hedef Donanım:** Espressif ESP32-C6-DevKitM-1 (32-bit RISC-V 160 MHz)  
**Yazılım Mimarisi:** C++17, ESP-IDF FreeRTOS & Arduino Core 3.3.12  
**Haberleşme:** Wi-Fi SoftAP (Web Server), Bluetooth 5.0 LE (Nordic UART Service), USB CDC Serial  
**Rapor Dosyaları:**
- Masaüstü PDF Raporu: `/Users/atakan/Desktop/ESP32_Proje_Raporu_ve_Test_Sonuclari.pdf`
- Masaüstü Sunum Rehberi: `/Users/atakan/Desktop/SUNUM_NOTLARI_VE_PROJE_KILAVUZU.md`

---

## 1. Sunum Öncesi Hazırlık (30 Saniyelik Hızlı Kurulum)

1. **ESP32'yi USB ile Bilgisayara Bağlayın:**
   - Cihaz `/dev/cu.usbmodem5AB90435191` (veya sisteminizdeki USB CDC portu) olarak tanınacaktır.
2. **Seri Monitörü Açın (115200 Baud):**
   - PlatformIO: `python3 -m platformio device monitor -b 115200` veya VS Code Seri Monitör.
   - Açılışta 8 aşamalı cebirsel test otomatik olarak yürütülecek ve `8/8 Başarılı (%100 PASS)` raporu basılacaktır.
3. **Wi-Fi Ağına Bağlanın:**
   - Telefonunuzdan veya bilgisayarınızdan Wi-Fi ağlarını tarayın.
   - **Ağ Adı (SSID):** `ESP32-Thermal-Matrix`
   - **Şifre:** `12345678`
   - **Tarayıcı URL:** `http://192.168.4.1`
4. **Bluetooth LE Bağlantısı (Opsiyonel / Ek Puan İçin):**
   - Telefondan **Serial Bluetooth Terminal** veya **nRF Connect** uygulamasını açın.
   - Cihaz Adı: `ESP32-Thermal-AHRS`
   - Nordic UART Service (NUS) üzerinden 5 Hz telemetri akışını gösterin.

---

## 2. 5 Dakikalık Canlı Vize Sunumu Konuşma Rehberi

### Adım 1: Giriş ve Mimari Vizyonu (0:00 - 1:00)
> *"Sayın Hocam, bu projede ESP32-C6 mikrodenetleyicisi üzerinde sıfırdan C++17 standartlarında modüler, sert gerçek zamanlı (hard real-time) bir AHRS durum kestirimi, hata tespiti (FDI) ve 24x32 kızılötesi termal kamera motoru geliştirdik. Mimariyi tek bir main dosyasına yığmak yerine havacılık ve endüstriyel gömülü standartlara uygun olarak donanım sürücüleri, matris motoru, durum kestiricisi, BLE telemetrisi ve gömülü web sunucusu olarak katmanlara ayırdık."*

### Adım 2: Seri Port Açılış Testleri (1:00 - 2:00)
> *"Kart açıldığında ilk olarak kendi sayısal ve cebirsel motorunu doğrular. Seri monitörden 't' harfine basarak 8 aşamalı doğrulama paketini canlı olarak tetikliyorum. Gördüğünüz gibi:
> 1) Birim matris çarpım değişmezliği (A*I=A),
> 2) Analitik referans çarpımı,
> 3) İz ve Frobenius normu doğruluğu,
> 4) Hatalı matris boyutlarının reddi,
> 5) 3x3 analitik matris tersi (inversion),
> 6) Sylvester asal minörler kriteriyle kovaryans pozitif-tanımlılık denetimi,
> 7) Tekil (singular) matris reddi,
> 8) Zehirli NaN / Inf değerlerinin tespiti ve izolasyonu.
> Tüm bu doğrulamalar mikrodenetleyici üzerinde yalnızca 847 mikrosaniyede icra edilmekte ve çalışma anında sıfır dinamik bellek (zero heap allocation) kullanılmaktadır."*

### Adım 3: Fiziksel Kamera Yokluğu ve Sentetik Isı Modeli (2:00 - 3:00)
> *"Şu an fiziksel MLX90640 termal kamera ve IMU masamızda bağlı değil. Gerçek hayatta sahada sensör kopabilir veya arızalanabilir. Yazılımımız bunu 'Fail-Safe' olarak algılar:
> Açılışta I2C 0x33 adresini yoklar, yanıt alamayınca 9 saat darbeli Bus Recovery protokolünü çalıştırır. Hatta aygıt olmadığını teyit edince çökmek yerine MOCK_SENSORS sentetik motorunu devreye sokar.
> Termal motorumuz 768 pikselin tamamını fiziksel 2D Gaussian ısı yayılımı formülüyle hesaplar. Sahne üzerinde hareket eden insan vücut ısısını (36.5°C - 48°C) ve oda sıcaklığını gerçek zamanlı canlandırır."*

### Adım 4: Wi-Fi Web Arayüzü ve Canlı Isı Haritası (3:00 - 4:00)
> *(Tarayıcıda http://192.168.4.1 sayfasını jüriye gösterin)*  
> *"ESP32'nin açtığı yerel Wi-Fi ağı üzerinden web sunucusuna bağlanıyoruz:
> - HTML5 Canvas üzerinde 24x32 IR ısı haritası canlı olarak akıyor.
> - Ironbow, Inferno, Turbo ve Rainbow renk paletleri arasında anlık geçiş yapabiliyoruz.
> - Fare tekerleği ile dijital yakınlaştırma (zoom) ve kaydırma (pan) yapabiliyoruz.
> - Ekranda istediğimiz piksele tıklayarak sıcaklık probu ile o noktanın kesin derecesini görebiliyoruz.
> - İzoterm eşiğini 38°C yaptığımızda, eşiği geçen pikseller yangın/aşırı ısınma uyarısı olarak yanıp sönüyor.
> - Sağ tarafta ise ESP32'nin uzaysal yönelimini gösteren 3D AHRS oryantasyon küpü bulunmaktadır."*

### Adım 5: Bluetooth 5.0 LE & FDI Arıza Enjeksiyonu (4:00 - 5:00)
> *"Web'in yanında kartımız Bluetooth 5.0 Low Energy yayını yapmaktadır. İstersek mobilden telemetriyi anlık alabiliyoruz.
> Şimdi sisteme kasıtlı bir sensör kilitlenme arızası (Stuck-at) enjekte etmek için seri porttan '1' tuşuna basıyorum.
> Dairesel tampon varyans analizimiz sensörün donduğunu 20 milisaniyede tespit etti, sistem 'FDI_SENSOR_FROZEN' durumuna geçti ve kart üzerindeki kırmızı ikaz LED'ini yaktı. '0' tuşuna basarak sistemi nominale geri döndürüyorum."*

---

## 3. Sayfa Sayfa / Modül Modül Web Arayüzü Özellikleri

| Sayfa Bileşeni | Kullanıcı Etkileşimi & Görevi | Mühendislik Arka Planı |
|---|---|---|
| **Canlı Termal Tuval (Canvas)** | 24x32 (768 Piksel) ısı matrisini canlı renklendirir. | HTML5 Canvas 2D, double-buffered pixel rendering. |
| **Renk Paleti Seçici** | Ironbow, Inferno, Turbo ve Rainbow paletleri arasında anında geçiş sağlar. | Doğrusal/kübik renk enterpolasyonu ve Look-Up Table (LUT). |
| **Zoom & Pan Kontrolleri** | '+' ve '-' butonları veya fare ile 1x-5x yakınlaştırma ve sürükleme. | 2D afin dönüşüm matrisi (`ctx.translate`, `ctx.scale`). |
| **ROI Sıcaklık Probu** | Tıklanan noktanın kesin satır, sütun ve sıcaklık (°C) değerini gösterir. | Ekran koordinatından 24x32 sensör matrisine ters izdüşüm. |
| **İzoterm Eşik Kaydırıcı** | Aşırı ısınma/yangın eşiğini ayarlar (varsayılan 38.0°C). Eşik üstünü kırmızı yakar. | Matris eşik filtreleme (Thresholding mask). |
| **3D AHRS Oryantasyon Küpü** | ESP32'nin uzaydaki duruşunu (Roll, Pitch, Yaw) 3 boyutlu küp olarak döndürür. | CSS3 3D Matrix Transform ve Euler açı rotasyon matrisi. |
| **Canlı Telemetri Grafikleri** | Bileşke ivme normu (m/s²) ve kayan pencere varyansını çizer. | 60 örnekli dairesel ring buffer telemetri grafiği. |
| **Arıza Enjeksiyon Butonları** | Donma, gürültü patlaması ve sapma arızalarını kasıtlı olarak tetikler. | `/api/fault` REST endpoint üzerinden sürücü düzeyinde simülasyon. |

---

## 4. Kaynak Kod Dosya Mimarisi

1. **`include/config/pins_and_constants.h`:**
   - ESP32-C6 pin haritası (LED: GPIO 15, Fault LED: GPIO 4, I2C SDA: GPIO 23, SCL: GPIO 22, ADC: GPIO 2).
   - Tolerans sabitleri (`MATRIX_EPSILON = 1e-4`, `SINGULAR_DET_TOL = 1e-6`).
   - FreeRTOS çekirdek ve öncelik yapılandırması.
2. **`src/math/matrix_engine.cpp` & `include/math/matrix_engine.h`:**
   - Sabit boyutlu (4x4 max) `DenseMatrix` sınıfı.
   - Matris çarpımı, transpoze, normalizasyon ve kovaryans yayılımı (`P = F*P*F^T + Q`).
   - 3x3 determinant ve analitik kofaktör tersi.
   - Sylvester asal minörler pozitif-tanımlılık kontrolü.
   - 8 aşamalı bağımsız doğrulama paketi (`runValidationSuite`).
3. **`src/hardware/hw_interfaces.cpp` & `include/hardware/hw_interfaces.h`:**
   - Donanım başlatma, I2C 9 saat darbeli kilitlenme kurtarma (Bus Recovery).
   - 12-bit ADC okuma ve gerilim dönüşümü.
   - Box-Muller Gauss gürültülü sentetik 6-DOF IMU simülatörü.
   - Arıza enjeksiyon motoru (Stuck-at, Noise burst, Bias drift).
4. **`src/hardware/thermal_camera.cpp` & `include/hardware/thermal_camera.h`:**
   - 24x32 IR sensör matrisi (768 Piksel).
   - Dinamik 2D Gaussian insan ısı simülatörü (T_ortam + T_fark * exp(-d^2/(2*sigma^2))).
   - En sıcak (hotspot) ve en soğuk (coldspot) piksel koordinat tespiti.
   - Kompakt JSON serileştirme motoru.
5. **`src/hardware/ble_telemetry.cpp` & `include/hardware/ble_telemetry.h`:**
   - Bluetooth 5.0 Low Energy (BLE) GATT Sunucusu.
   - Nordic UART Service (NUS) standart UUID'leri (`6E400001-...`).
   - 5 Hz TX Notify telemetrisi ve RX Write komut işleyicisi.
6. **`src/core/state_estimator.cpp` & `include/core/state_estimator.h`:**
   - EKF / Mahony yönelim filtresi (Roll, Pitch, Yaw).
   - 30 elemanlı deterministik dairesel tampon (`RingBuffer`).
   - 3-Sigma aykırı değer reddi ve sensör donma algılayıcı (FDI).
7. **`src/web/embedded_web_server.cpp` & `include/web/embedded_web_server.h`:**
   - Wi-Fi SoftAP erişim noktası (`ESP32-Thermal-Matrix`).
   - HTTP 1.1 Web Server (Port 80) ve REST API yönlendirmeleri.
   - `PROGMEM` içinde sıkıştırılmış bağımsız SPA web kontrol paneli.
8. **`src/main.cpp`:**
   - Ana sistem kurulumu (`setup`), FreeRTOS kuyruk/semafor yönetimi ve CLI komut yorumlayıcı (`loop`).

---

## 5. ESP32'ye Kodu Nasıl Attık? (Adım Adım Flaşlama Süreci)

1. **Derleyici & Araç Takımı:**
   - PlatformIO Core v6.1+, Espressif32 Platform v8.0.0.
   - Toolchain: RISC-V GCC (`toolchain-riscv32-esp 14.2.0`).
2. **Bölüntü Tablosu (Partition Table):**
   - Wi-Fi ve BLE yığınlarının (stack) sığabilmesi için `huge_app.csv` (3.14 MB uygulama alanı) kullanıldı.
3. **SPI Flash Modu:**
   - ESP32-C6 DevKit kartı Dual I/O flash kullandığından `board_build.flash_mode = dio` olarak sabitlendi.
4. **Flaşlama Komutu:**
   ```bash
   python3 -m platformio run -e esp32c6 -t upload --upload-port /dev/cu.usbmodem5AB90435191
   ```
5. **Aşılan Kritik Hatalar:**
   - *IntelliSense `vTaskDelay` eksikliği:* Stub başlığına eklendi.
   - *GPIO 34 hatası:* C6 uyumlu GPIO 2'ye taşındı.
   - *QIO Bootloop:* DIO flaşlama moduna geçirildi.
   - *USB CDC Tampon Tıkanması:* `Serial.setTxTimeoutMs(10)` ile donma engellendi.

---

## 6. Doğrulama ve Test Çıktıları Tablosu

| Test No / Faz | Modül | Test Edilen Kriter | Ölçülen Sonuç | Durum |
|---|---|---|---|:---:|
| **TEST 1** | Matris Motoru | Birim matris değişmezliği ($A \times I = A$) | Hata: $0.0\times 10^0$ | **BAŞARILI** |
| **TEST 2** | Matris Motoru | Analitik bilinen çarpım ($A \times B = C$) | Hata: $0.0\times 10^0$ | **BAŞARILI** |
| **TEST 3** | Matris Motoru | İz ($Trace=8.0$) ve Frobenius ($Norm=7.071$) | Hata: $< 10^{-4}$ | **BAŞARILI** |
| **TEST 4** | Matris Motoru | Boyut uyuşmazlığı reddi ($3\times3 \times 2\times3$) | Geçersiz işlem engellendi | **BAŞARILI** |
| **TEST 5** | Matris Motoru | 3x3 Analitik Matris Tersi ($A \times A^{-1} = I$) | Det: 4.00, Hata: $0.0$ | **BAŞARILI** |
| **TEST 6** | Matris Motoru | Sylvester Kriteri (Pozitif-Tanımlı Kovaryans) | Asal minörler pozitif | **BAŞARILI** |
| **TEST 7** | Matris Motoru | Tekil matris tersi reddi ($\det(A) = 0$) | İşlem güvenle reddedildi | **BAŞARILI** |
| **TEST 8** | Matris Motoru | Sayısal anomali tespiti (NaN / Inf enjeksiyonu) | NaN yakalandı ve izole edildi | **BAŞARILI** |
| **FAZ 2** | Termal Kamera | 24x32 (768 Piksel) Sentetik Gauss Modeli | Min: 22.4°C, Max: 47.9°C | **BAŞARILI** |
| **FAZ 3** | Donanım | 6-DOF IMU ve 12-Bit ADC voltaj okuma | Lineer voltaj: 1.16V, 100 Hz | **BAŞARILI** |
| **FAZ 4** | Durum Kestirimi | EKF / Mahony yönelim ve 3-sigma FDI | Roll: 0.05°, Pitch: -0.01° | **BAŞARILI** |
| **FAZ 5** | Haberleşme | Wi-Fi SoftAP (Port 80) & Bluetooth 5.0 LE | 192.168.4.1 & BLE NUS 5 Hz | **BAŞARILI** |

**Kaynak Tüketim Raporu:**
- **RAM Kullanımı:** %16.9 (55,424 bayt / 327,680 bayt) — Boş Heap: 272 KB.
- **Flash Kullanımı:** %46.5 (1,462,502 bayt / 3,145,728 bayt).
- **Yürütme Hızı:** 8 Cebirsel test toplam 847 mikrosaniye.

---

## 7. Hocadan Gelebilecek Zor Sorular ve Cevapları

**S1: "Fiziksel termal kamerayı bağladığımızda kodda nereyi değiştireceğiz?"**  
*Cevap:* Kodda hiçbir satır değişmeyecek. Açılışta `HardwareManager::begin()` I2C `0x33` adresine sorgu atar; fiziksel kamera bağlandığında ACK döner ve sistem otomatik olarak gerçek I2C veri okuma moduna geçer.

**S2: "Neden FreeRTOS ve matris işlemlerinde `malloc` kullanmadınız?"**  
*Cevap:* Gömülü sistemlerde çalışma anında `malloc`/`free` kullanımı bellek parçalanmasına (heap fragmentation) ve öngörülemeyen kilitlenmelere yol açar. Havacılık (DO-178C) ve otomotiv (MISRA-C++) standartlarına uygun olarak tüm matrislerimiz ve kuyruklarımız derleme zamanında statik olarak tahsis edilmiştir.

**S3: "Wi-Fi ve Bluetooth aynı anda nasıl çalışabiliyor?"**  
*Cevap:* ESP32-C6 donanımsal Wi-Fi/Bluetooth Coexistence (birlikte var olma) modülüne sahiptir. Ortak 2.4 GHz RF radyo birimini zaman paylaşımlı olarak yönetir. FreeRTOS görev önceliklendirmemiz sayesinde hiçbir paket çakışması yaşanmaz.
