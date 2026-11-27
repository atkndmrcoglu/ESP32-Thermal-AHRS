# 8 HAFTALIK MÜHENDİSLİK GELİŞTİRME GÜNLÜĞÜ (ENGINEERING LOG)
## ESP32 Çift Çekirdekli IMU Durum Kestirimi, FDI ve Matris Doğrulama Motoru

Bu belge, projenin 8 haftalık yoğun Ar-Ge ve gömülü yazılım geliştirme sürecini, mimari tasarım kararlarını, karşılaşılan donanımsal/matematiksel darboğazları ve uygulanan mühendislik çözümlerini belgeler.

---

### HAFTA 1: Sistem Gereksinimleri ve Donanım Pin Mimarisi
- **Hedef:** ESP32 DevKit V1 mikrodenetleyicisi üzerinde sensör çevre birimlerinin pin haritasının ve veri yollarının belirlenmesi.
- **Tasarım Kararları:**
  - I2C hattı için standart donanımsal pinler (`SDA: GPIO 21`, `SCL: GPIO 22`) seçildi ve 400 kHz Fast-Mode frekansı hedeflendi.
  - SPI veri yolu (`SCK: 18`, `MISO: 19`, `MOSI: 23`, `CS: 5`) yüksek hızlı harici bellek / sensör genişlemesi için ayrıldı.
  - Analog giriş olarak yalnızca giriş (input-only) modunda çalışan ve dahili zayıflatıcı (11 dB) ile 0-3.3V aralığını okuyabilen `ADC1_CH6 (GPIO 34)` atandı.
- **Karşılaşılan Problem:** `ADC2` pinlerinin Wi-Fi açıkken ESP32 donanım kısıtlaması nedeniyle ADC olarak kullanılamaması.
- **Çözüm:** Sistemin sadece `ADC1` bloğuna bağlı GPIO 34 üzerinden çalıştırılması kararlaştırıldı.

---

### HAFTA 2: I2C Veriyolu Kilitlenme Darboğazı ve Bus Recovery Tasarımı
- **Hedef:** Donanım bağlantısı koptuğunda veya köle aygıt (slave) SDA hattını LOW seviyesinde rehin tuttuğunda sistemin sonsuz döngüye girmesini (watchdog crash) engellemek.
- **Mühendislik Çözümü (9-Clock Bus Recovery):**
  - I2C hattı kilitlendiğinde mikrodenetleyici I2C çevre birimini yazılımsal olarak kapatır (`Wire.end()`).
  - SCL pini genel çıkış (GPIO output), SDA pini giriş (pull-up) yapılır.
  - SCL hattına 9 kez saat darbesi (clock pulse) basılarak köle aygıtın dâhili kaydırma yazmacını (shift register) boşaltması ve SDA hattını serbest bırakması sağlanır.
  - Ardından yazılımsal STOP koşulu üretilerek donanım I2C tekrar ayağa kaldırılır.
  - `recoverI2CBus()` fonksiyonu prototiplendi ve doğrulandı.

---

### HAFTA 3: Deterministik Matris Cebri Motoru ($O(1)$ Bellek Mimarisi)
- **Hedef:** Kayan noktalı (floating-point) 3x3 ve 4x4 matris işlemlerini dinamik bellek (`malloc`/`new`) kullanmadan gerçekleştirmek.
- **Neden Dinamik Bellek Yasaklandı?**
  - Gömülü sistemlerde dinamik bellek tahsisi zamanla heap parçalanmasına (heap fragmentation) yol açar.
  - Worst-case execution time (WCET) deterministik değildir.
- **Geliştirilen Altyapı:**
  - Sabit boyutlu `DenseMatrix` yapısı kurgulandı.
  - Matris çarpımı ($C = A \cdot B$), transpozisyon ve ağırlıklı sensör kalibrasyon modeli ($y = W \cdot x + b$) yazıldı.
  - Boyut uyumu runtime kontrolü ile matris boyut uyuşmazlıklarının hafıza taşmasına (buffer overflow) yol açması engellendi.

---

### HAFTA 4: 3x3 Matris Tersi (Inversion) ve Tekillik (Singularity) Koruması
- **Hedef:** Kalman filtreleri ve yönelim dönüşümleri için gerekli olan 3x3 matris tersi fonksiyonunun geliştirilmesi.
- **Uygulanan Yöntem:** Cramer Kuralı / Adjugate (Ek Matris) Transpozu.
- **Mühendislik Eşiği:**
  - $\det(A) = a_{00}(a_{11}a_{22} - a_{12}a_{21}) - a_{01}(a_{10}a_{22} - a_{12}a_{20}) + a_{02}(a_{10}a_{21} - a_{11}a_{20})$ formülü kodlandı.
  - Eğer $|\det(A)| < 10^{-6}$ ise matris tekil (singular) kabul edilip işlem iptal edilir ve sıfıra bölme hatası (`SIGFPE`) engellenir.
- **Birim Test:** $A \cdot A^{-1} = I$ eşitliği $10^{-4}$ hata payı ile doğrulandı.

---

### HAFTA 5: Kovaryans Yayılımı ve Sylvester Pozitif-Tanımlılık Denetimi
- **Hedef:** Durum kestirimi filtrelerinde hata kovaryans matrisinin ($P$) geçerliliğinin garanti edilmesi.
- **Matematiksel Kural:** Bir kovaryans matrisi mutlaka simetrik ve pozitif tanımlı ($x^T P x > 0$) olmak zorundadır. Aksi halde filtre ıraksar (divergence).
- **Sylvester Kriteri Uygulaması:**
  1. $D_1 = P_{00} > 0$
  2. $D_2 = P_{00}P_{11} - P_{01}P_{10} > 0$
  3. $D_3 = \det(P) > 0$
  4. Simetri: $|P_{ij} - P_{ji}| < \epsilon$
- Kovaryans zaman yayılımı ($P_{k|k-1} = F P F^T + Q$) sıfır heap tahsisiyle çalıştırıldı.

---

### HAFTA 6: Yüksek Doğruluklu 6-DOF Sentetik Fizik Motoru & Gauss Gürültüsü
- **Hedef:** Fiziksel donanım bağlı değilken, yerçekimi fiziğini ve sensör dinamiklerini birebir simüle eden bir gömülü simülatör yazmak.
- **Geliştirilen Model:**
  - **Dinamik Yörünge:** Açısal titreşim ve coning/sculling hareketleri ($Roll = 4.5^\circ \sin(1.8t)$, $Pitch = 2.8^\circ \cos(1.2t)$).
  - **Yerçekimi İzdüşümü:** Yerçekimi vektörü ($9.80665\ \text{m/s}^2$) gövde eksenlerine yönelim açısı üzerinden projekte edildi.
  - **Box-Muller Gauss Gürültü Üreteci:** Düzgün dağılımlı (uniform) iki pseudo-random sayıdan tam normal dağılımlı ($\mu=0, \sigma=0.05\ \text{m/s}^2$) beyaz gürültü üreten algoritma yazıldı.
  - **Termal Kayma Modeli:** Çip içi kalıp sıcaklığına ($\sim 25-28^\circ\text{C}$) bağlı jiroskop sıfır noktası kayması (bias drift) eklendi.

---

### HAFTA 7: Hata Tespiti ve İzolasyonu (FDI) & Dairesel Tampon (Ring Buffer)
- **Hedef:** Sensör arızalarını ve sahte verileri anında tespit eden savunmacı bir güvenlik katmanı eklemek.
- **Bileşenler:**
  1. **Dairesel Tampon (RingBuffer):** 16 elemanlık sabit dizi üzerinde kayan pencere ortalaması ($\mu$) ve varyansı ($\sigma^2$) hesabı.
  2. **Sensör Donması (Stuck-At Fault) Tespiti:** Ardışık 15 örnek boyunca (150 ms) sensör değerinde hiçbir değişim olmazsa sensörün kilitlendiği alarmı verilir (`SENSOR_FROZEN`).
  3. **3-Sigma Aykırı Değer Reddi (Outlier Rejection):** Anlık ivme büyüklüğü $| ||a|| - \mu | > 3.0\sigma$ ise mekanik şok veya darbe olarak etiketlenip oryantasyon filtresine sokulmaz.
  4. **Zamanlama Kayması (Jitter) İzleme:** Örnekleme aralığı $10\ \text{ms} \pm 4\ \text{ms}$ sınırını aşarsa sistem uyarılır.

---

### HAFTA 8: FreeRTOS Çift Çekirdek Entegrasyonu, Canlı HUD & Savunma Testleri
- **Hedef:** Çift çekirdekli asenkron FreeRTOS mimarisi, canlı VT100 CLI ve vize sunumu savunma senaryoları.
- **Çekirdek Bölüşümü:**
  - **Core 0 (`Task_Acquisition`):** 100 Hz periyodik deterministik örnekleme (`vTaskDelayUntil`).
  - **Core 1 (`Task_Estimation` & CLI):** Kuyruktan (`Queue`) veri tüketimi, matris durum kestirimi, FDI ve VT100 HUD dashboard.
- **Canlı Arıza Enjeksiyon Altyapısı (`f` komutu):**
  - Sunum esnasında tek tuşla donma (stuck), darbe gürültüsü (burst noise), I2C askısı (deadlock) veya NaN enjeksiyonu yapılarak FDI katmanının arızayı canlıda nasıl izole ettiği kanıtlandı.
