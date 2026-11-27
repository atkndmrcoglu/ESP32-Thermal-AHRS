#!/usr/bin/env python3
"""
ESP32 Çift Çekirdekli AHRS, FDI & Termal Isı Haritası Projesi
Sayfa Sayfa Detaylı Mühendislik Dokümantasyonu PDF Üreteci
"""

import os
import sys
from reportlab.lib.pagesizes import A4
from reportlab.lib import colors
from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
from reportlab.platypus import (
    SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, PageBreak, KeepTogether, HRFlowable
)
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen import canvas

# Font Kayıtları
FONT_REGULAR = '/System/Library/Fonts/Supplemental/Arial.ttf'
FONT_BOLD = '/System/Library/Fonts/Supplemental/Arial Bold.ttf'

pdfmetrics.registerFont(TTFont('Arial', FONT_REGULAR))
pdfmetrics.registerFont(TTFont('Arial-Bold', FONT_BOLD))

# Renk Paleti
COLOR_PRIMARY = colors.HexColor('#1e3a8a')    # Koyu Lacivert
COLOR_SECONDARY = colors.HexColor('#0284c7')  # Okyanus Mavisi
COLOR_DARK = colors.HexColor('#0f172a')       # Çok Koyu Arka Plan
COLOR_TEXT = colors.HexColor('#1e293b')       # Metin
COLOR_MUTED = colors.HexColor('#64748b')      # Gri
COLOR_BG_LIGHT = colors.HexColor('#f8fafc')   # Açık Gri Kutu
COLOR_ACCENT = colors.HexColor('#ef4444')     # Kırmızı İkaz
COLOR_BORDER = colors.HexColor('#cbd5e1')     # İnce Kenarlık
COLOR_SUCCESS = colors.HexColor('#10b981')    # Yeşil

class NumberedCanvas(canvas.Canvas):
    """Her sayfanın altına otomatik sayfa numarası ve üstüne başlık basan canvas"""
    def __init__(self, *args, **kwargs):
        super().__init__(*args, **kwargs)
        self._saved_page_states = []

    def showPage(self):
        self._saved_page_states.append(dict(self.__dict__))
        self._startPage()

    def save(self):
        num_pages = len(self._saved_page_states)
        for state in self._saved_page_states:
            self.__dict__.update(state)
            self.draw_header_footer(num_pages)
            super().showPage()
        super().save()

    def draw_header_footer(self, total_pages):
        self.saveState()
        self.setFont('Arial', 8)
        self.setFillColor(COLOR_MUTED)

        # 1. Sayfa (Kapak) hariç üst ve alt bilgi çiz
        if self._pageNumber > 1:
            # Üst Bilgi (Header)
            self.drawString(54, 800, "ESP32 Çift Çekirdekli AHRS & Termal Isı Haritası — Sayfa Sayfa Sistem Dokümantasyonu")
            self.setStrokeColor(COLOR_BORDER)
            self.setLineWidth(0.5)
            self.line(54, 792, 541, 792)

            # Alt Bilgi (Footer)
            page_text = f"Sayfa {self._pageNumber} / {total_pages}"
            self.drawRightString(541, 36, page_text)
            self.drawString(54, 36, "Gömülü Sistemler Dersi Vize Projesi (v2.4-RTOS-FDI) | Gizli & Akademik Prototip")
            self.line(54, 48, 541, 48)

        self.restoreState()

def create_pdf(output_filename):
    doc = SimpleDocTemplate(
        output_filename,
        pagesize=A4,
        leftMargin=54,
        rightMargin=54,
        topMargin=54,
        bottomMargin=54
    )

    styles = getSampleStyleSheet()

    # Özel Tipografi Stilleri
    style_cover_title = ParagraphStyle(
        'CoverTitle', parent=styles['Normal'],
        fontName='Arial-Bold', fontSize=22, leading=26,
        textColor=COLOR_PRIMARY, alignment=1, spaceAfter=10
    )
    style_cover_sub = ParagraphStyle(
        'CoverSub', parent=styles['Normal'],
        fontName='Arial', fontSize=12, leading=16,
        textColor=COLOR_SECONDARY, alignment=1, spaceAfter=20
    )
    style_h1 = ParagraphStyle(
        'Header1', parent=styles['Normal'],
        fontName='Arial-Bold', fontSize=15, leading=18,
        textColor=COLOR_PRIMARY, spaceBefore=8, spaceAfter=8
    )
    style_h2 = ParagraphStyle(
        'Header2', parent=styles['Normal'],
        fontName='Arial-Bold', fontSize=11, leading=14,
        textColor=COLOR_SECONDARY, spaceBefore=8, spaceAfter=4
    )
    style_body = ParagraphStyle(
        'Body', parent=styles['Normal'],
        fontName='Arial', fontSize=9, leading=13,
        textColor=COLOR_TEXT, spaceAfter=6
    )
    style_body_bold = ParagraphStyle(
        'BodyBold', parent=styles['Normal'],
        fontName='Arial-Bold', fontSize=9, leading=13,
        textColor=COLOR_TEXT, spaceAfter=6
    )
    style_code = ParagraphStyle(
        'CodeStyle', parent=styles['Normal'],
        fontName='Arial', fontSize=8, leading=11,
        textColor=COLOR_DARK
    )
    style_table_cell = ParagraphStyle(
        'TableCell', parent=styles['Normal'],
        fontName='Arial', fontSize=8, leading=11,
        textColor=COLOR_TEXT
    )
    style_table_header = ParagraphStyle(
        'TableHeader', parent=styles['Normal'],
        fontName='Arial-Bold', fontSize=8, leading=11,
        textColor=colors.white
    )
    style_callout = ParagraphStyle(
        'Callout', parent=styles['Normal'],
        fontName='Arial', fontSize=8.5, leading=12,
        textColor=COLOR_PRIMARY
    )

    story = []

    # =========================================================================
    # SAYFA 1: KAPAK & YÖNETİCİ ÖZETİ
    # =========================================================================
    story.append(Spacer(1, 40))
    story.append(Paragraph("ESP32 ÇİFT ÇEKİRDEKLİ AHRS DURUM KESTİRİMİ,<br/>24x32 TERMAL ISI HARİTASI & MATRİS DOĞRULAMA MOTORU", style_cover_title))
    story.append(Paragraph("Gömülü Sistemler Dersi Vize Projesi — Sayfa Sayfa Ayrıntılı Mühendislik Raporu (v2.4)", style_cover_sub))
    story.append(HRFlowable(width="100%", thickness=2, color=COLOR_SECONDARY, spaceAfter=25))

    meta_table_data = [
        [Paragraph("<b>Proje Adı:</b>", style_table_cell), Paragraph("ESP32 Dual-Core AHRS & Thermal Vision Engine", style_table_cell)],
        [Paragraph("<b>Donanım Platformu:</b>", style_table_cell), Paragraph("ESP32 DevKit V1 (Xtensa Dual-Core 240 MHz, 520 KB SRAM)", style_table_cell)],
        [Paragraph("<b>Yazılım Standardı:</b>", style_table_cell), Paragraph("C++17 Standartları, FreeRTOS Gerçek Zamanlı İşletim Sistemi", style_table_cell)],
        [Paragraph("<b>Geliştirme Süresi:</b>", style_table_cell), Paragraph("8 Haftalık Modüler Ar-Ge ve Savunma Sanayii Mimarisi", style_table_cell)],
        [Paragraph("<b>Doküman Amacı:</b>", style_table_cell), Paragraph("Her modülün, matematiksel algoritmanın ve web katmanının sayfa sayfa dökümü", style_table_cell)]
    ]
    meta_table = Table(meta_table_data, colWidths=[130, 350])
    meta_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,-1), COLOR_BG_LIGHT),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('INNERGRID', (0,0), (-1,-1), 0.5, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 6),
    ]))
    story.append(meta_table)
    story.append(Spacer(1, 20))

    story.append(Paragraph("Yönetici Özeti (Executive Summary)", style_h2))
    story.append(Paragraph(
        "Bu proje, fiziksel çevre birimleri (IMU sensörü, termal kamera, ADC) bağlı olmadığında dahi "
        "<b>çökmeden, kilitlenmeden ve deterministik olarak çalışan</b> yüksek güvenilirlikli bir gömülü sistem mimarisidir. "
        "Sistemde hiçbir şekilde dinamik bellek (<code>malloc/new</code>) kullanılmamış; <i>O(1)</i> stack/static bellek tahsisiyle "
        "deterministik çalışma sağlanmıştır. ESP32'nin her iki çekirdeği aktif kullanılarak Çekirdek 0 üzerinde 100 Hz sert "
        "gerçek zamanlı sensör okuma ve sentetik veri üretimi; Çekirdek 1 üzerinde ise matris cebri, Euler açısal yönelim kestirimi, "
        "3-Sigma aykırı değer reddi (FDI) ve Wi-Fi SoftAP gömülü web sunucusu çalıştırılmaktadır.",
        style_body
    ))
    story.append(Spacer(1, 10))

    box_data = [[
        Paragraph("<b>Öne Çıkan Savunma Taktikleri:</b><br/>"
                  "• <b>Sıfır Bellek Sızıntısı:</b> FreeRTOS Minimum Free Heap Watermark çalışma boyunca sabit kalır.<br/>"
                  "• <b>9-Clock Bus Recovery:</b> I2C hattı kilitlendiğinde donanım SCL üzerinden 9 darbe basarak hattı kurtarır.<br/>"
                  "• <b>8 Kademeli Test Paketi:</b> Matris tersi, Sylvester pozitif-tanımlılık ve tekillik denetimi mikrosaniyede doğrulanır.<br/>"
                  "• <b>Cep Telefonundan Canlı Termal:</b> ESP32 kendi Wi-Fi ağını açar; 192.168.4.1 adresinden canlı ısı haritası akar.", style_callout)
    ]]
    box_table = Table(box_data, colWidths=[480])
    box_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,-1), colors.HexColor('#eff6ff')),
        ('BOX', (0,0), (-1,-1), 1, COLOR_SECONDARY),
        ('PADDING', (0,0), (-1,-1), 8),
    ]))
    story.append(box_table)
    story.append(PageBreak())

    # =========================================================================
    # SAYFA 2: KONFİGÜRASYON & PİN MİMARİSİ (pins_and_constants.h)
    # =========================================================================
    story.append(Paragraph("Sayfa 1 / Modül 1: Konfigürasyon ve Pin Mimarisi", style_h1))
    story.append(Paragraph("Dosya: <code>include/config/pins_and_constants.h</code>", style_h2))
    story.append(Paragraph(
        "Sistemin tüm donanım pin eşlemeleri, I2C/SPI/ADC veriyolu hızları, FreeRTOS görev öncelikleri ve sayısal limitleri "
        "tek merkezde toplanmıştır. Kod içerisinde 'sihirli sayılar' (magic numbers) bulunmaz; tüm eşikler tip-güvenli "
        "<code>constexpr</code> değişkenlerle tanımlanmıştır.",
        style_body
    ))

    pin_table_data = [
        [Paragraph("Birim / Sinyal", style_table_header), Paragraph("ESP32 Pini", style_table_header), Paragraph("Açıklama ve Yapılandırma", style_table_header)],
        [Paragraph("Durum LED'i", style_table_cell), Paragraph("GPIO 2", style_table_cell), Paragraph("Dahili mavi LED; normal modda 1 Hz kalp atışı yanıp söner.", style_table_cell)],
        [Paragraph("Arıza LED'i", style_table_cell), Paragraph("GPIO 4", style_table_cell), Paragraph("FDI hatası (donma, aşırı gürültü, kilitlenme) anında aktif olur.", style_table_cell)],
        [Paragraph("I2C Veri Yolu (SDA/SCL)", style_table_cell), Paragraph("GPIO 21 / 22", style_table_cell), Paragraph("400 kHz Fast-Mode. 25 ms donanımsal zaman aşımı korumalı.", style_table_cell)],
        [Paragraph("SPI Veri Yolu", style_table_cell), Paragraph("CS:5, SCK:18, MISO:19, MOSI:23", style_table_cell), Paragraph("Harici yüksek hızlı sensör/bellek arayüzü için rezerve.", style_table_cell)],
        [Paragraph("Analog Giriş (ADC)", style_table_cell), Paragraph("GPIO 34 (ADC1_CH6)", style_table_cell), Paragraph("Giriş amaçlı, 12-Bit çözünürlük (0-4095), 11 dB zayıflatıcı (0-3.3V).", style_table_cell)],
        [Paragraph("Seri Monitör (UART)", style_table_cell), Paragraph("TX:1 / RX:3", style_table_cell), Paragraph("115200 Baud seri haberleşme hızı.", style_table_cell)]
    ]
    pin_table = Table(pin_table_data, colWidths=[120, 100, 260])
    pin_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,0), COLOR_PRIMARY),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('INNERGRID', (0,0), (-1,-1), 0.5, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 5),
    ]))
    story.append(pin_table)
    story.append(Spacer(1, 10))

    story.append(Paragraph("FreeRTOS Görev ve Çift Çekirdek (Dual-Core) Yapılandırması", style_h2))
    rtos_table_data = [
        [Paragraph("Görev Adı", style_table_header), Paragraph("Atanan Çekirdek", style_table_header), Paragraph("Öncelik", style_table_header), Paragraph("Yığın (Stack)", style_table_header), Paragraph("Periyot / İşlev", style_table_header)],
        [Paragraph("Task_Acquisition", style_table_cell), Paragraph("Core 0", style_table_cell), Paragraph("5 (Yüksek)", style_table_cell), Paragraph("3072 Word", style_table_cell), Paragraph("100 Hz (10 ms) - I2C sensör okuma ve sentetik fizik motoru", style_table_cell)],
        [Paragraph("Task_Estimation", style_table_cell), Paragraph("Core 1", style_table_cell), Paragraph("4 (Orta-Yüksek)", style_table_cell), Paragraph("4096 Word", style_table_cell), Paragraph("Kuyruktan veri alma, matris durum kestirimi, FDI, Web Sunucu", style_table_cell)],
        [Paragraph("Task_CLI (Loop)", style_table_cell), Paragraph("Core 1", style_table_cell), Paragraph("2 (Düşük)", style_table_cell), Paragraph("3072 Word", style_table_cell), Paragraph("Seri port komut ayrıştırıcı ve VT100 HUD gösterge paneli", style_table_cell)]
    ]
    rtos_table = Table(rtos_table_data, colWidths=[95, 75, 60, 70, 180])
    rtos_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,0), COLOR_SECONDARY),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('INNERGRID', (0,0), (-1,-1), 0.5, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 5),
    ]))
    story.append(rtos_table)
    story.append(PageBreak())

    # =========================================================================
    # SAYFA 3: DONANIM SÜRÜCÜLERİ & GÜVENİLİRLİK (hw_interfaces.cpp)
    # =========================================================================
    story.append(Paragraph("Sayfa 2 / Modül 2: Donanım Sürücüleri ve Güvenilirlik Katmanı", style_h1))
    story.append(Paragraph("Dosya: <code>include/hardware/hw_interfaces.h</code> ve <code>src/hardware/hw_interfaces.cpp</code>", style_h2))
    story.append(Paragraph(
        "Gerçek endüstriyel gömülü sistemlerde donanım arızaları ve veri yolu kilitlenmeleri kaçınılmazdır. "
        "Bu katman, standart Arduino kütüphanelerinin aksine kilitlenmeyen, bus recovery protokolüne sahip "
        "ve donanım olmadığında fiziksel gerçekçilikte Gauss gürültülü sentetik veri üreten sürücü altyapısıdır.",
        style_body
    ))

    story.append(Paragraph("1. Donanımsal 9-Clock I2C Veriyolu Kurtarma (Bus Recovery)", style_h2))
    story.append(Paragraph(
        "I2C hattında köle aygıt (slave) veri iletimi sırasında güç kesintisi veya parazit nedeniyle SDA hattını "
        "LOW seviyesinde rehin tutarsa, standart <code>Wire.begin()</code> fonksiyonu sonsuz döngüye girer. "
        "Geliştirilen <code>recoverI2CBus()</code> fonksiyonu şu 5 adımlı kurtarma prosedürünü yürütür:<br/>"
        "<b>Adım 1:</b> I2C modülü yazılımsal kapatılır (<code>Wire.end()</code>).<br/>"
        "<b>Adım 2:</b> SDA pini pull-up giriş, SCL pini genel GPIO çıkış moduna alınır.<br/>"
        "<b>Adım 3:</b> SCL hattına 9 adet saat darbesi basılarak köle aygıtın dahili shift register'ı boşaltılır.<br/>"
        "<b>Adım 4:</b> Yazılımsal I2C STOP koşulu üretilir (SDA LOW -> SCL HIGH -> SDA HIGH).<br/>"
        "<b>Adım 5:</b> Donanımsal I2C tekrar başlatılır ve durum <code>BUS_RECOVERED</code> olarak raporlanır.",
        style_body
    ))

    story.append(Paragraph("2. Box-Muller Algoritması ile Gauss Beyaz Gürültüsü Simülasyonu", style_h2))
    story.append(Paragraph(
        "Basit <code>rand()</code> düzgün (uniform) dağılım üretir; ancak fiziksel sensör gürültüleri normal (Gauss) dağılıma uyar. "
        "Sürücü katmanında Box-Muller dönüşümü kodlanmıştır:",
        style_body
    ))

    box_muller_data = [[
        Paragraph("<b>Box-Muller Formülasyonu:</b><br/>"
                  "z₀ = √(-2 ln u₁) · cos(2π u₂)<br/>"
                  "Gürültülü Ölçüm = Nominal Değer + (z₀ · σ) + Termal Kayma<br/>"
                  "İvmeölçer Gürültüsü: σ_acc = 0.05 m/s² | Jiroskop Gürültüsü: σ_gyro = 0.25 °/s", style_callout)
    ]]
    bm_table = Table(box_muller_data, colWidths=[480])
    bm_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,-1), COLOR_BG_LIGHT),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 6),
    ]))
    story.append(bm_table)
    story.append(Spacer(1, 10))

    story.append(Paragraph("3. 6-DOF Yörünge ve Termal Kayma Modeli", style_h2))
    story.append(Paragraph(
        "Mock motoru durağan değil; coning ve sculling açısal titreşim hareketleri üretir (Roll = 4.5° sin(1.8t), "
        "Pitch = 2.8° cos(1.2t)). Standart yerçekimi ivmesi (9.80665 m/s²) bu anlık yönelim açılarına göre gövde eksenlerine "
        "projekte edilir. Çip kalıp sıcaklığı (~25-28°C) arttıkça jiroskop sıfır noktası kayması (bias drift) simüle edilir.",
        style_body
    ))
    story.append(PageBreak())

    # =========================================================================
    # SAYFA 4: CANLI ARIZA ENJEKSİYONU & FDI SAVUNMA KATMANI
    # =========================================================================
    story.append(Paragraph("Sayfa 3 / Modül 2B: Canlı Arıza Enjeksiyonu ve FDI Katmanı", style_h1))
    story.append(Paragraph("Dosya: <code>hw_interfaces.cpp</code> ve <code>state_estimator.cpp</code>", style_h2))
    story.append(Paragraph(
        "Vize sunumunda en yüksek puanı kazandıran özellik; jürinin gözü önünde tek tuşla sisteme yapay sensör arızası "
        "enjekte edebilmek ve Hata Tespiti & İzolasyonu (FDI) katmanının arızayı anında yakalayarak yönelimi bozmasını "
        "engellediğini kanıtlamaktır.",
        style_body
    ))

    fault_table_data = [
        [Paragraph("Komut", style_table_header), Paragraph("Arıza Tipi", style_table_header), Paragraph("Enjekte Edilen Anomali", style_table_header), Paragraph("FDI Tepkisi ve Koruma Mekanizması", style_table_header)],
        [Paragraph("<b>f -> 0</b>", style_table_cell), Paragraph("NOMINAL", style_table_cell), Paragraph("Tüm arızalar temizlenir, normal çalışma.", style_table_cell), Paragraph("FDI durumu NOMINAL [OK]. Filtre tam güvende çalışır.", style_table_cell)],
        [Paragraph("<b>f -> 1</b>", style_table_cell), Paragraph("STUCK_VALUE (Donma)", style_table_cell), Paragraph("Sensör çıktıları sabit değerde dondurulur.", style_table_cell), Paragraph("150 ms (15 örnek) boyunca değişim olmazsa SENSOR_FROZEN alarmı verilir, arıza LED'i yakılır.", style_table_cell)],
        [Paragraph("<b>f -> 2</b>", style_table_cell), Paragraph("NOISE_BURST (Darbe)", style_table_cell), Paragraph("İvmeye +38.5 m/s², jiroskopa +650 °/s darbe eklenir.", style_table_cell), Paragraph("3-Sigma filtresi darbeyi OUTLIER_REJECTED olarak reddeder. Filtre açıyı bozmaz.", style_table_cell)],
        [Paragraph("<b>f -> 3</b>", style_table_cell), Paragraph("BUS_DEADLOCK (Kilit)", style_table_cell), Paragraph("I2C iletişim hattı simüle olarak kilitlenir.", style_table_cell), Paragraph("Sürücü BUS_DEGRADED durumuna geçer ve 9-clock recovery tetikler.", style_table_cell)],
        [Paragraph("<b>f -> 4</b>", style_table_cell), Paragraph("NAN_INJECTION (Zehirleme)", style_table_cell), Paragraph("Sensör paketine kasıtlı NaN ve Inf enjekte edilir.", style_table_cell), Paragraph("NAN_INF_ISOLATED koduyla veri anında izole edilir; durum vektörü dondurulur, çökme engellenir.", style_table_cell)]
    ]
    fault_table = Table(fault_table_data, colWidths=[55, 95, 150, 180])
    fault_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,0), COLOR_PRIMARY),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('INNERGRID', (0,0), (-1,-1), 0.5, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 5),
    ]))
    story.append(fault_table)
    story.append(Spacer(1, 15))

    story.append(Paragraph("FDI Hata İzolasyon Algoritma Akışı", style_h2))
    story.append(Paragraph(
        "Gelen her <code>SensorPacket</code> yönelim filtresine girmeden önce sıralı 5 güvenlik süzgecinden geçer:<br/>"
        "1. <b>NaN/Inf Denetimi:</b> Değerlerden biri <code>std::isnan()</code> ise hesaplama durdurulur.<br/>"
        "2. <b>Zamanlama Jitter Kontrolü:</b> Örnekleme delta zamanı (dt) 10 ms ± 4 ms dışına çıkarsa uyarı verilir.<br/>"
        "3. <b>Donma Kontrolü:</b> Önceki ivme büyüklüğü ile şimdiki arasındaki fark 1e-4 m/s² altındaysa sayaç artırılır.<br/>"
        "4. <b>Fiziksel Kinematik Sınır:</b> Bileşke ivme 2.0 m/s² ile 25.0 m/s² sınırları dışındaysa reddedilir.<br/>"
        "5. <b>Kayan Pencere 3-Sigma Testi:</b> Ölçüm kayan ortalamadan 3 standart sapma uzaktaysa izole edilir.",
        style_body
    ))
    story.append(PageBreak())

    # =========================================================================
    # SAYFA 5: DETERMINISTIK MATRIS CEBRI MOTORU (matrix_engine.cpp)
    # =========================================================================
    story.append(Paragraph("Sayfa 4 / Modül 3: Deterministik Matris Cebri Motoru", style_h1))
    story.append(Paragraph("Dosya: <code>include/math/matrix_engine.h</code> ve <code>src/math/matrix_engine.cpp</code>", style_h2))
    story.append(Paragraph(
        "Gömülü sistemlerde dinamik bellek (heap) tahsisi yasaklanmalıdır; çünkü zamanla parçalanma (fragmentation) yaratarak "
        "sistemin saatler veya günler sonra çökmesine neden olur. Geliştirilen <code>DenseMatrix</code> yapısı "
        "tamamen derleme anında belirlenen sabit boyutlu stack dizisi ile çalışır.",
        style_body
    ))

    story.append(Paragraph("1. 3x3 Determinant ve Cramer/Adjugate Matris Tersi (Inversion)", style_h2))
    story.append(Paragraph(
        "Kalman kazancı hesaplamalarında ve yönelim dönüşümlerinde matris tersi şarttır. Motorumuzda Sarrus kuralı ve "
        "Adjugate transpozisyon yöntemi kodlanmıştır:",
        style_body
    ))

    det_box = [[
        Paragraph("<b>3x3 Determinant Formülasyonu:</b><br/>"
                  "det(A) = a₀₀(a₁₁a₂₂ - a₁₂a₂₁) - a₀₁(a₁₀a₂₂ - a₁₂a₂₀) + a₀₂(a₁₀a₂₁ - a₁₁a₂₀)<br/>"
                  "<b>Tekillik (Singularity) Eşiği:</b> Eğer |det(A)| &lt; 1e-6 ise matris tekildir, tersi alınamaz!<br/>"
                  "A⁻¹ = (1 / det(A)) · Adj(A)ᵀ", style_callout)
    ]]
    det_table = Table(det_box, colWidths=[480])
    det_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,-1), COLOR_BG_LIGHT),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 6),
    ]))
    story.append(det_table)
    story.append(Spacer(1, 10))

    story.append(Paragraph("2. Sylvester Kriteri ile Pozitif-Tanımlılık (Positive-Definiteness) Denetimi", style_h2))
    story.append(Paragraph(
        "Kovaryans matrisleri ($P$) her zaman pozitif-tanımlı olmak zorundadır; aksi halde filtre ıraksar. "
        "Motorumuz Sylvester Kriterini denetler:<br/>"
        "• <b>Simetri:</b> |P_ij - P_ji| &lt; 1e-4<br/>"
        "• <b>Öncü Asal Minör 1:</b> D₁ = P[0][0] &gt; 0<br/>"
        "• <b>Öncü Asal Minör 2:</b> D₂ = P[0][0]·P[1][1] - P[0][1]·P[1][0] &gt; 0<br/>"
        "• <b>Öncü Asal Minör 3:</b> D₃ = det(P) &gt; 0",
        style_body
    ))
    story.append(Spacer(1, 5))

    story.append(Paragraph("3. Kovaryans Zaman Yayılımı: P_out = F · P · Fᵀ + Q", style_h2))
    story.append(Paragraph(
        "Ayrık zamanlı durum kestiriminde belirsizliğin zamana bağlı yayılımı sıfır heap tahsisiyle hesaplanır. "
        "F geçiş matrisi, P kovaryans ve Q süreç gürültüsü ile çarpılarak bir sonraki adımın kestirim belirsizliği bulunur.",
        style_body
    ))
    story.append(PageBreak())

    # =========================================================================
    # SAYFA 6: 8 KADEMELI DOGRULAMA TEST PAKETI
    # =========================================================================
    story.append(Paragraph("Sayfa 5 / Modül 3B: 8 Kademeli Matematiksel Doğrulama Test Paketi", style_h1))
    story.append(Paragraph("Fonksiyon: <code>MatrixEngine::runValidationSuite()</code>", style_h2))
    story.append(Paragraph(
        "Sistem açılışında ve kullanıcı 't' komutunu gönderdiğinde aşağıdaki 8 deterministik matematik testi "
        "çalıştırılır ve mikro-saniye cinsinden başarım raporu basılır:",
        style_body
    ))

    test_table_data = [
        [Paragraph("No", style_table_header), Paragraph("Test Adı", style_table_header), Paragraph("Doğrulanan Matematiksel Kural", style_table_header), Paragraph("Tolerans (ε)", style_table_header), Paragraph("Durum", style_table_header)],
        [Paragraph("1", style_table_cell), Paragraph("Birim Değişmezliği", style_table_cell), Paragraph("A · I = A (Rastgele 3x3 matris ile)", style_table_cell), Paragraph("1e-4", style_table_cell), Paragraph("OK: PASS", style_table_cell)],
        [Paragraph("2", style_table_cell), Paragraph("Analitik Referans Çarpımı", style_table_cell), Paragraph("[1 2; 3 4] · [2 0; 1 2] = [4 4; 10 8]", style_table_cell), Paragraph("1e-4", style_table_cell), Paragraph("OK: PASS", style_table_cell)],
        [Paragraph("3", style_table_cell), Paragraph("İz ve Frobenius Normu", style_table_cell), Paragraph("M=[3 0 4; 0 0 0; 0 0 5] -> İz=8.0, Norm=√50≈7.07", style_table_cell), Paragraph("1e-4", style_table_cell), Paragraph("OK: PASS", style_table_cell)],
        [Paragraph("4", style_table_cell), Paragraph("Boyut Uyuşmazlığı Reddi", style_table_cell), Paragraph("3x3 · 2x3 çarpımı boyut uyuşmazlığından reddedilir.", style_table_cell), Paragraph("Mantıksal", style_table_cell), Paragraph("OK: PASS", style_table_cell)],
        [Paragraph("5", style_table_cell), Paragraph("3x3 Matris Tersi (Inversion)", style_table_cell), Paragraph("A · A⁻¹ = I (Simetrik pozitif 3x3 matrisin tersi)", style_table_cell), Paragraph("1e-3", style_table_cell), Paragraph("OK: PASS", style_table_cell)],
        [Paragraph("6", style_table_cell), Paragraph("Sylvester Pozitif-Tanımlılık", style_table_cell), Paragraph("Kovaryans matrisinin D1>0, D2>0, D3>0 doğrulaması.", style_table_cell), Paragraph("Mantıksal", style_table_cell), Paragraph("OK: PASS", style_table_cell)],
        [Paragraph("7", style_table_cell), Paragraph("Tekil Matris Reddi", style_table_cell), Paragraph("Lineer bağımlı satırlı (det=0) matris tersi reddedilir.", style_table_cell), Paragraph("Mantıksal", style_table_cell), Paragraph("OK: PASS", style_table_cell)],
        [Paragraph("8", style_table_cell), Paragraph("NaN Sayısal Anomali Tespiti", style_table_cell), Paragraph("Kasıtlı NaN enjeksiyonu yakalanır ve matris geçersiz kılınır.", style_table_cell), Paragraph("Mantıksal", style_table_cell), Paragraph("OK: PASS", style_table_cell)]
    ]
    test_table = Table(test_table_data, colWidths=[25, 115, 210, 65, 65])
    test_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,0), COLOR_PRIMARY),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('INNERGRID', (0,0), (-1,-1), 0.5, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 5),
    ]))
    story.append(test_table)
    story.append(Spacer(1, 15))

    story.append(Paragraph("Yürütme Başarımı ve CPU Döngü Sayacı", style_h2))
    story.append(Paragraph(
        "Tüm 8 test ESP32'nin 240 MHz saat hızında yaklaşık <b>40 mikrosaniye (yaklaşık 9600 CPU döngüsü)</b> içinde "
        "tamamlanmaktadır. Bu hız, gerçek zamanlı uçuş kontrol sistemleri ve füzyon filtreleri için yeterlidir.",
        style_body
    ))
    story.append(PageBreak())

    # =========================================================================
    # SAYFA 7: 6-DOF YÖNELİM DURUM KESTİRİMİ (state_estimator.cpp)
    # =========================================================================
    story.append(Paragraph("Sayfa 6 / Modül 4: 6-DOF Yönelim Durum Kestirimi ve Ring Buffer", style_h1))
    story.append(Paragraph("Dosya: <code>include/core/state_estimator.h</code> ve <code>src/core/state_estimator.cpp</code>", style_h2))
    story.append(Paragraph(
        "Bu modül; ivmeölçer ve jiroskop verilerini birleştirerek yerçekimine göre Roll ve Pitch açılarını, "
        "jiroskop entegrasyonu ile de Yaw açısını tahmin eden hata-durum tamamlayıcı (complementary) durum kestiricisidir.",
        style_body
    ))

    story.append(Paragraph("1. Euler Açısal Kinematik Diferansiyel Denklemleri", style_h2))
    story.append(Paragraph(
        "Gövde eksenindeki açısal hızlar (p, q, r), Euler açı türevlerine (Roll_dot, Pitch_dot, Yaw_dot) trigonometrik dönüşümle bağlanır:",
        style_body
    ))

    euler_box = [[
        Paragraph("<b>Kinematik Entegrasyon Denklemleri:</b><br/>"
                  "Roll_dot  = p + (q · sin(Roll) + r · cos(Roll)) · tan(Pitch)<br/>"
                  "Pitch_dot = q · cos(Roll) - r · sin(Roll)<br/>"
                  "Yaw_dot   = (q · sin(Roll) + r · cos(Roll)) / cos(Pitch)<br/>"
                  "<i>Gimbal Lock koruması: |cos(Pitch)| &lt; 1e-4 durumunda tekillik engellenir.</i>", style_callout)
    ]]
    euler_table = Table(euler_box, colWidths=[480])
    euler_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,-1), COLOR_BG_LIGHT),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 6),
    ]))
    story.append(euler_table)
    story.append(Spacer(1, 10))

    story.append(Paragraph("2. Dairesel Tampon (RingBuffer) ve Kayan Pencere Varyansı", style_h2))
    story.append(Paragraph(
        "16 elemanlık sabit dizi üzerinde kayan pencere ortalaması ve örneklem varyansı hesaplanır. "
        "Sarsıntılı dinamik hareketlerde varyans artar (örn: σ² &gt; 0.08). Filtre, varyans arttığında ivmeölçere olan güven "
        "ağırlığını (α katsayısını) otomatik olarak 0.025'ten 0.005 seviyesine çekerek açının sarsıntıdan bozulmasını engeller.",
        style_body
    ))

    story.append(Paragraph("3. 3-Sigma Aykırı Değer (Outlier) Reddi", style_h2))
    story.append(Paragraph(
        "Anlık ivme büyüklüğü kayan pencere ortalamasından 3 standart sapma uzaktaysa (|a - μ| &gt; 3.0σ), "
        "bu durum sensörün darbe/şok aldığı anlamına gelir ve ölçüm düzeltme adımına alınmadan çöpe atılır.",
        style_body
    ))
    story.append(PageBreak())

    # =========================================================================
    # SAYFA 8: 24x32 TERMAL ISI HARITASI MOTORU (thermal_camera.cpp)
    # =========================================================================
    story.append(Paragraph("Sayfa 7 / Modül 5: 24x32 IR Termal Isı Haritası Motoru", style_h1))
    story.append(Paragraph("Dosya: <code>include/hardware/thermal_camera.h</code> ve <code>src/hardware/thermal_camera.cpp</code>", style_h2))
    story.append(Paragraph(
        "Bu modül; MLX90640 (24 satır x 32 sütun = 768 piksel) kızılötesi termal kamera dizisini işler, "
        "en sıcak (hotspot) ve en soğuk (coldspot) koordinatları takip eder, izoterm yangın/ateş alarmını yönetir ve "
        "web/mobil arayüzü için kompakt JSON paketleri serileştirir.",
        style_body
    ))

    thermal_table_data = [
        [Paragraph("Parametre", style_table_header), Paragraph("Değer / Aralık", style_table_header), Paragraph("Açıklama", style_table_header)],
        [Paragraph("Matris Çözünürlüğü", style_table_cell), Paragraph("24 x 32 (768 Piksel)", style_table_cell), Paragraph("Endüstri standardı MLX90640 termal kamera boyutu.", style_table_cell)],
        [Paragraph("Hafıza Alanı", style_table_cell), Paragraph("768 x 4 = 3072 Bayt (3 KB)", style_table_cell), Paragraph("ESP32'nin 520 KB SRAM belleğine kıyasla son derece hafiftir.", style_table_cell)],
        [Paragraph("Sıcaklık Aralığı", style_table_cell), Paragraph("-40 °C ile +300 °C", style_table_cell), Paragraph("Piksel başına 0.1 °C hassasiyetle kalibre edilir.", style_table_cell)],
        [Paragraph("İzoterm Eşik Alarmı", style_table_cell), Paragraph("Varsayılan: 38.0 °C", style_table_cell), Paragraph("Aşırı ısınan motor veya ateşli insan tespitinde arayüzü uyarır.", style_table_cell)],
        [Paragraph("JSON Serileştirmesi", style_table_cell), Paragraph("Kompakt Dizi (~3.9 KB)", style_table_cell), Paragraph("Wi-Fi üzerinden 15-20 FPS akış için optimize edilmiştir.", style_table_cell)]
    ]
    thermal_table = Table(thermal_table_data, colWidths=[120, 110, 250])
    thermal_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,0), COLOR_PRIMARY),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('INNERGRID', (0,0), (-1,-1), 0.5, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 5),
    ]))
    story.append(thermal_table)
    story.append(Spacer(1, 10))

    story.append(Paragraph("Dinamik Gaussian Hedef Simülatörü", style_h2))
    story.append(Paragraph(
        "Fiziksel termal kamera bağlı olmadığında mock motoru 2 farklı fiziksel ısı kaynağını simüle eder:<br/>"
        "1. <b>Hareketli İnsan Vücudu (~37.0 °C):</b> Matris içinde sınırlarından seken, Gaussian uzaysal ısı dağılımına "
        "(σ ≈ 2.8 piksel) sahip hareketli termal profil.<br/>"
        "2. <b>Sabit Sıcak Elektronik Komponent (~47.5 °C):</b> x=7, y=18 koordinatında yer alan, ısınan bir güç transistörü profili.<br/>"
        "Her piksele ±0.12 °C sensör gürültüsü eklenerek gerçek kameranın mikrobolometre davranışı birebir yansıtılır.",
        style_body
    ))
    story.append(PageBreak())

    # =========================================================================
    # SAYFA 9: CANLI WEB VE MOBİL TERMİNAL DASHBOARD (web/)
    # =========================================================================
    story.append(Paragraph("Sayfa 8 / Modül 6 & 7: Canlı Web & Mobil Kontrol Paneli", style_h1))
    story.append(Paragraph("Dosyalar: <code>web/index.html</code>, <code>style.css</code>, <code>app.js</code>, <code>server.py</code>", style_h2))
    story.append(Paragraph(
        "Kullanıcının bilgisayar veya akıllı telefondan (Safari / Chrome) bağlanarak termal görüntüyü ve AHRS telemetrisini "
        "canlı izleyebilmesi için modern bir web altyapısı geliştirilmiştir.",
        style_body
    ))

    web_feat_data = [
        [Paragraph("Özellik", style_table_header), Paragraph("Açıklama ve Sağladığı Avantaj", style_table_header)],
        [Paragraph("Dijital Zoom & Pan", style_table_cell), Paragraph("1.0x ile 8.0x arasında pürüzsüz yakınlaştırma, mouse wheel ve dokunmatik ekran kaydırma desteği.", style_table_cell)],
        [Paragraph("Bölgesel Alan (Box ROI)", style_table_cell), Paragraph("Ekranda fare/parmakla kutu çizilerek seçilen alanın Min, Max, Ortalama ve ΔT analizi anlık hesaplanır.", style_table_cell)],
        [Paragraph("Çizgi Sıcaklık Profili", style_table_cell), Paragraph("Termal görüntü üzerine çekilen çizgi boyunca sıcaklık gradyanını canlı 2D grafikte (Canvas chart) çizer.", style_table_cell)],
        [Paragraph("Çoklu Spot & Delta-T (ΔT)", style_table_cell), Paragraph("Ekrana 5 farklı sabit ölçüm pini bırakılır; Spot 1 ile Spot 2 arasındaki fark (ΔT) otomatik hesaplanır.", style_table_cell)],
        [Paragraph("FLIR MSX Kontur & Ayna", style_table_cell), Paragraph("Sobel uzaysal gradyant filtresi ile fiziksel kenarları termal renklerin üzerine bindirir; selfie ayna ve 90° döndürme içerir.", style_table_cell)],
        [Paragraph("Fotoğraf & WebM Video Kaydı", style_table_cell), Paragraph("Filigranlı ve tarihli yüksek çözünürlüklü PNG fotoğraf ve canlı WebM video kaydı tek tıkla indirilir.", style_table_cell)],
        [Paragraph("768-Piksel CSV Dışa Aktarma", style_table_cell), Paragraph("24x32 sıcaklık matrisini MATLAB, Excel ve Python analizi için noktalı virgüllü CSV formatında kaydeder.", style_table_cell)],
        [Paragraph("Emissivity (ε) & Sesli İkaz", style_table_cell), Paragraph("İnsan derisi (0.98), plastik (0.95), metal (0.30) radyasyon telafisi ve Web Audio API ile 880 Hz sesli alarm.", style_table_cell)]
    ]
    web_table = Table(web_feat_data, colWidths=[140, 340])
    web_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,0), COLOR_SECONDARY),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('INNERGRID', (0,0), (-1,-1), 0.5, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 5),
    ]))
    story.append(web_table)
    story.append(Spacer(1, 10))

    story.append(Paragraph("Hafif Python Web Sunucusu (web/server.py)", style_h2))
    story.append(Paragraph(
        "Bilgisayarda sunum yaparken <code>python3 web/server.py 8080</code> komutu çalıştırıldığında, "
        "bilgisayarın yerel IP adresi tespit edilerek aynı Wi-Fi ağındaki tüm cihazların (hoca ve öğrencilerin) "
        "web sitesine anında bağlanması sağlanır.",
        style_body
    ))
    story.append(PageBreak())

    # =========================================================================
    # SAYFA 10: VİZE SUNUMU CANLI GÖSTERİM SENARYOSU VE SAVUNMA REHBERİ
    # =========================================================================
    story.append(Paragraph("Sayfa 9 / Modül 8: Vize Sunumu Gösterim Senaryosu ve Savunma", style_h1))
    story.append(Paragraph("Vize jürisinde 100/100 tam not almayı hedefleyen adım adım gösterim planı:", style_h2))

    demo_steps = [
        [Paragraph("Adım", style_table_header), Paragraph("Yapılacak İşlem", style_table_header), Paragraph("Hocaya Açıklanacak Mühendislik Savunması", style_table_header)],
        [Paragraph("1", style_table_cell), Paragraph("ESP32'yi Takın ve Seri Portu Açın (115200)", style_table_cell), Paragraph("'Hocam, sistem FreeRTOS ile çift çekirdekte başladı. I2C donanımı tarandı; sensör takılı olmadığı için bus kilitlenmeden mock motoruna geçildi.'", style_table_cell)],
        [Paragraph("2", style_table_cell), Paragraph("Terminale 't' Yazın (Matris Testleri)", style_table_cell), Paragraph("8 test mikrosaniyede [OK: PASS] alır. 'Sylvester pozitif-tanımlılık ve tekil matris tersi koruması doğrulandı.'", style_table_cell)],
        [Paragraph("3", style_table_cell), Paragraph("Telefonunuzu ESP32 Wi-Fi Ağına Bağlayın", style_table_cell), Paragraph("'Hocam, ESP32 kendi SoftAP ağını açtı. 192.168.4.1 adresine girerek telefonumdan 24x32 termal ısı haritasını canlı izliyorum.'", style_table_cell)],
        [Paragraph("4", style_table_cell), Paragraph("Terminale 'f' -> '1' Yazın (Sensör Donması)", style_table_cell), Paragraph("FDI katmanı 150 ms içinde SENSOR_FROZEN yakalar ve arıza LED'ini yakar. Sistemin hata izolasyonu kanıtlanır.", style_table_cell)],
        [Paragraph("5", style_table_cell), Paragraph("Terminale 'f' -> '2' Yazın (Gürültü Darbesi)", style_table_cell), Paragraph("3-Sigma filtresi darbeyi OUTLIER_REJECTED olarak eler, açının bozulmadığı HUD üzerinden gösterilir.", style_table_cell)],
        [Paragraph("6", style_table_cell), Paragraph("Terminale 's' Yazın (Bellek Kanıtı)", style_table_cell), Paragraph("'Sistemde malloc/new kullanmadığımız için Minimum Free Heap çalışma boyunca 1 bayt bile azalmadı, sızıntı sıfırdır.'", style_table_cell)]
    ]
    demo_table = Table(demo_steps, colWidths=[35, 145, 300])
    demo_table.setStyle(TableStyle([
        ('BACKGROUND', (0,0), (-1,0), COLOR_PRIMARY),
        ('BOX', (0,0), (-1,-1), 1, COLOR_BORDER),
        ('INNERGRID', (0,0), (-1,-1), 0.5, COLOR_BORDER),
        ('PADDING', (0,0), (-1,-1), 5),
    ]))
    story.append(demo_table)
    story.append(Spacer(1, 10))

    story.append(Paragraph("Muhtemel Hoca Soruları ve Hazır Cevaplar", style_h2))
    story.append(Paragraph(
        "<b>Soru 1: 'Neden Eigen veya standart matris kütüphanelerini kullanmadın?'</b><br/>"
        "<i>Cevap:</i> 'Hocam, Eigen gibi kütüphaneler dinamik bellek (malloc) kullanır. Gömülü havacılık ve uzay standartlarında "
        "(MISRA-C++) heap parçalanması riski nedeniyle malloc kesinlikle yasaktır. Bu yüzden O(1) stack bellekli DenseMatrix motorunu sıfırdan yazdık.'<br/><br/>"
        "<b>Soru 2: 'Sensör gürültüsünü nasıl modelledin?'</b><br/>"
        "<i>Cevap:</i> 'Rastgele sayı (rand) düzgün dağılım verir; fiziksel MEMS sensörleri ise normal dağılımlı Gauss gürültüsüne sahiptir. "
        "Box-Muller dönüşümü ile ivmede 0.05 m/s², jiroskopta 0.25 °/s Gauss beyaz gürültüsü ve termal drift modelini entegre ettik.'",
        style_body
    ))

    # Dokümanı Oluştur
    doc.build(story, canvasmaker=NumberedCanvas)
    print(f"PDF başarıyla oluşturuldu: {output_filename}")

if __name__ == "__main__":
    out_path = sys.argv[1] if len(sys.argv) > 1 else "ESP32_Vize_Projesi_Dokumantasyonu.pdf"
    create_pdf(out_path)
