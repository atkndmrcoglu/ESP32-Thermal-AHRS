# ESP32 Çift Çekirdekli AHRS & Canlı Termal Isı Haritası Web Sistemi
## Gömülü Sistemler Dersi Vize Projesi (v2.4-RTOS-FDI-THERMAL)

Bu proje; ESP32 (Xtensa LX6 Dual-Core) mikrodenetleyicisi üzerinde **C++17** ve **FreeRTOS** mimarisiyle sıfırdan geliştirilmiş, donanım bağlı olmadığında dahi **çökmeden çalışan**, **24x32 (768 Piksel) IR termal ısı haritasını işleyip bilgisayar ve akıllı telefonlarda (iOS/Android) canlı gösteren gömülü web sunucusuna**, **hata tespit ve izolasyon (FDI) katmanına** ve **deterministik matris cebri motoruna** sahip savunma/endüstriyel sınıf bir sistemdir.

---

## 1. Mimari Genel Bakış ve Çift Çekirdek (Dual-Core) Yük Dağılımı

```text
┌─────────────────────────────────────────┐       ┌─────────────────────────────────────────┐
│           ESP32 ÇEKİRDEK 0 (Core 0)     │       │           ESP32 ÇEKİRDEK 1 (Core 1)     │
│   Sert Gerçek Zamanlı (Hard Real-Time)  │       │     Matematik & Gömülü Web Sunucusu     │
├─────────────────────────────────────────┤       ├─────────────────────────────────────────┤
│                                         │       │                                         │
│   [Task_Acquisition] (100 Hz / dt=10ms) │       │   [Task_Estimation & Web Server]        │
│   - FreeRTOS vTaskDelayUntil            │       │   - 3x3 Kalibrasyon Matris Dönüşümü     │
│   - I2C Donanım Okuma / Bus Recovery    │       │   - Euler Açısal Kinematik Entegrasyon  │
│   - 24x32 IR Termal Kamera Motoru       │       │   - Hata Kovaryans Yayılımı (P=FPFᵀ+Q)  │
│     (Gaussian Dinamik Hedef Simülatörü) │       │   - Kayan Pencere Varyansı & 3-Sigma    │
│   - Box-Muller Gauss Gürültülü          │       │   - Wi-Fi SoftAP HTTP Web Sunucusu      │
│     Sentetik 6-DOF Mock Motoru          │       │     (Mobil & PC Canlı Termal Akış)      │
│   - Canlı Arıza Enjektörü               │       │   - Etkileşimli CLI & VT100 HUD         │
│                                         │       │                                         │
└───────────────────┬─────────────────────┘       └───────────────────▲─────────────────────┘
                    │                                                 │
                    └────────────► [FreeRTOS Queue] ──────────────────┘
                               (SensorPacket, Len: 10)
```

---

## 2. Proje Dizin Yapısı

```text
/Users/atakan/Downloads/btu/
├── platformio.ini                   # C++17, FreeRTOS, 115200 baud derleyici yapılandırması
├── README.md                        # Kapsamlı sistem ve canlı sunum rehberi
├── docs/
│   └── ENGINEERING_LOG.md           # 8 Haftalık detaylı Ar-Ge ve mühendislik geliştirme günlüğü
├── web/
│   ├── index.html                   # Mobil uyumlu canlı termal web kontrol paneli
│   ├── style.css                    # Modern koyu tema, glassmorphism, responsive grid
│   ├── app.js                       # Bilinear interpolasyon, Ironbow/Jet/Turbo LUT, WebSerial
│   └── server.py                    # Bilgisayar için hafif bağımsız Python HTTP sunucusu
├── include/
│   ├── config/
│   │   └── pins_and_constants.h     # Pin haritası, yazmaçlar, FreeRTOS öncelikleri, FDI limitleri
│   ├── hardware/
│   │   ├── hw_interfaces.h          # 9-Clock bus recovery, I2C sürücüsü ve Gauss gürültülü mock
│   │   └── thermal_camera.h         # 24x32 IR termal kamera, hotspot takibi ve JSON serileştirme
│   ├── math/
│   │   └── matrix_engine.h          # 3x3 Determinant, ters alma, Sylvester denetimi, kovaryans
│   ├── core/
│   │   └── state_estimator.h        # Dairesel tampon (RingBuffer), 6-DOF yönelim ve FDI filtresi
│   └── web/
│       └── embedded_web_server.h    # ESP32 dâhili Wi-Fi SoftAP ve gömülü HTTP sunucusu
└── src/
    ├── hardware/
    │   ├── hw_interfaces.cpp        # Donanım katmanı, Box-Muller formülü, canlı arıza enjektörü
    │   └── thermal_camera.cpp       # Termal matris işleme, izoterm alarmı, Gaussian hareketli hedef
    ├── math/
    │   └── matrix_engine.cpp        # Deterministik matris işlemleri ve 8 kademeli test paketi
    ├── core/
    │   └── state_estimator.cpp      # Kayan pencere varyansı, 3-sigma filtreleme, adaptif füzyon
    ├── web/
    │   └── embedded_web_server.cpp  # SoftAP yönetimi, PROGMEM gömülü web dashboard, REST API
    └── main.cpp                     # FreeRTOS görevleri, kuyruklar, VT100 HUD ve komut ayrıştırıcı
```

---

## 3. Canlı Termal Isı Haritası ve Web Arayüzü Özellikleri

### A. Görüntüleme ve Analiz Yetenekleri
1. **Bilinear (Çift Doğrusal) İnterpolasyon:** 24x32 (768 piksel) ham termal veri, tarayıcıda HTML5 Canvas üzerinde $640 \times 480$ pürüzsüz yüksek çözünürlüklü termal gradyanlara dönüştürülür. İstenirse ham piksel moduna geçilebilir.
2. **Endüstri Standardı Renk Paletleri:**
   - **Ironbow:** FLIR termal kameralarının klasik standardı (Siyah-Mor-Kırmızı-Turuncu-Sarı-Beyaz).
   - **Turbo:** Google tarafından geliştirilen yüksek kontrastlı algısal termal palet.
   - **Jet:** Klasik mavi-yeşil-sarı-kırmızı spektrumu.
   - **White-Hot / Black-Hot:** Askeri gece görüş ve endüstriyel monokrom paletler.
3. **Otomatik Nokta Takibi (Dynamic Crosshairs):**
   - **Hotspot (En Sıcak Nokta):** Kırmızı çapraz imleç ve sıcaklık rozeti ile anlık takip edilir.
   - **Coldspot (En Soğuk Nokta):** Mavi çapraz imleç ve sıcaklık rozeti ile anlık takip edilir.
4. **İzoterm Eşik Alarmı:** Yangın veya ateşli hastalık tespiti için belirlenen eşik (örn: $38.0^\circ\text{C}$) aşıldığında sistem arayüzde yanıp sönen kırmızı alarm verir.
5. **Noktasal Sıcaklık Probu:** Ekranda veya mobilde termal görüntünün herhangi bir yerine dokunulduğunda/tıklandığında o koordinatın tam sıcaklığı anında ekranda gösterilir.

---

## 4. Bilgisayar ve Akıllı Telefondan Canlı Bağlantı Yöntemleri

### Yöntem 1: Doğrudan ESP32 Wi-Fi SoftAP Üzerinden (Sıfır Kurulum - En Etkileyici)
*Sunum esnasında internet veya bilgisayar sunucusuna ihtiyaç duymaz:*
1. ESP32 kartına enerji verin.
2. Telefonunuzun veya bilgisayarınızın Wi-Fi ayarlarını açın ve **`ESP32-Thermal-AHRS`** ağına bağlanın (Şifre: **`22051806`**).
3. Telefonunuzun tarayıcısından (Safari veya Chrome) **`http://192.168.4.1`** adresine gidin.
4. Canlı termal ısı haritasını ve açısal yönelimi telefonunuzun ekranından canlı izleyin!

### Yöntem 2: Bilgisayarda Python Sunucusu ile (Gelişmiş Web Dashboard)
1. Proje ana dizinindeyken terminalden çalıştırın:
   ```bash
   python3 web/server.py 8080
   ```
2. Terminalde çıkan adresi açın (Örn: `http://localhost:8080` veya yerel ağdaki telefonunuzdan `http://192.168.1.xxx:8080`).
3. Açılan web sitesinde:
   - **Dahili Simülatör:** Donanımsız canlı test için anında akar.
   - **WebSerial API:** "WebSerial API ile Bağlan" butonuna basarak doğrudan USB portundan tek tıkla canlı veri çekebilirsiniz.
   - **Wi-Fi Bağlantısı:** ESP32'nin IP adresini yazarak doğrudan bağlanabilirsiniz.

---

## 5. Etkileşimli Seri Port Komut Kılavuzu (115200 Baud)

| Tuş | Komut Adı | Açıklama |
| :---: | :--- | :--- |
| **`r`** | **Tek Döngü Denetim** | IMU, 24x32 termal kamera, kalibre vektör, kovaryans diyagonali ve FDI durumunu basar. |
| **`t`** | **8 Aşamalı Test Paketi** | Matris tersi, Sylvester kriteri, analitik çarpım ve NaN tespiti testlerini mikro-saniye cinsinden koşturur. |
| **`w`** | **Wi-Fi & Web Durumu** | SoftAP SSID, şifre ve web sunucu bağlantı adresini görüntüler. |
| **`d`** | **VT100 HUD Dashboard** | Canlı, otomatik yenilenen terminal gösterge panelini açar/kapatır. |
| **`f`** | **Canlı Arıza Enjeksiyonu** | Canlı arıza menüsünü açar (`0`: Normal, `1`: Donma, `2`: Gürültü Darbesi, `3`: Bus Deadlock, `4`: NaN Zehirleme). |
| **`s`** | **Sistem Telemetrisi** | FreeRTOS heap durumu, minimum boş heap su izi, çalışma süresi ve kalibrasyon matrisleri. |
| **`c`** | **Canlı Akış** | 10 Hz hızında sürekli telemetri akışını başlatır/durdurur. |
| **`p`** | **CSV Plotter Modu** | Seri Çizici (Serial Plotter) için `Roll,Pitch,Yaw,Norm,Var` formatında çıktı üretir. |
| **`m`** | **Mock / Donanım** | Mock simülasyonu ile gerçek fiziksel sensör okuma modunu anlık değiştirir. |
| **`h`** | **Yardım** | Komut listesini görüntüler. |

---

## 6. Vize Sunumu Canlı Gösterim Senaryosu

1. **Açılış:** ESP32'yi takın, terminalde Wi-Fi SoftAP ve I2C başlatma loglarını gösterin.
2. **Matematik Motoru:** Terminalde `t` tuşlayarak 8 testin (Sylvester, Inversion, Norm) mikro-saniyeler içinde geçtiğini kanıtlayın.
3. **Cep Telefonu ile Canlı Bağlantı:**
   - Hocaya: *"Hocam, ESP32 kendi Wi-Fi ağını açtı. Cep telefonunuzdan `ESP32-Thermal-AHRS` ağına bağlanıp `192.168.4.1` yazarak canlı termal kamerayı ve yönelim telemetrisini telefonunuzdan görebilirsiniz"* deyin.
   - Bilgisayar ekranından `python3 web/server.py` çalıştırıp projeksiyon cihazına da yansıtın.
4. **Termal Analiz & İzoterm Alarmı:**
   - Ekranda dinamik hareketli insanın ($37.0^\circ\text{C}$) ve sıcak elektronik parçanın ($47.0^\circ\text{C}$) otomatik takip edildiğini (Hotspot Red Crosshair), izoterm alarmının çalıştığını ve dokunulan piksellerin sıcaklığının okunduğunu gösterin.
5. **Arıza Enjeksiyonu:**
   - Terminalde `f` -> `1` (Donma) ve `f` -> `2` (Gürültü Darbesi) basarak sistemin hata tespiti ve izolasyonu (FDI) yeteneğini canlıda gösterin.
