/**
 * ESP32 Pro Termal Kamera, Gelişmiş Ölçüm & Telemetri İstemcisi
 * 
 * - Yakınlaştırma (Zoom & Pan: 1x - 8x, Mouse Wheel, Touch Pinch)
 * - Bölgesel Alan Seçimi (Box ROI: Min, Max, Mean, Delta-T)
 * - Çizgi Sıcaklık Profili Grafiği (Line Profile Chart)
 * - Çoklu Spot Noktaları (Spot 1 - Spot 5) ve Diferansiyel Delta-T Hesabı
 * - MSX Kenar Vurgulama, Ayna ve 90° Döndürme
 * - Fotoğraf Çekme (PNG), Video Kaydı (WebM), 768-Piksel CSV Dışa Aktarma
 * - Dondurma (Freeze Frame), Sesli Alarm (Web Audio API), Emissivity Telafisi
 */

const ROWS = 24;
const COLS = 32;

// Durum Değişkenleri
let currentPalette = 'ironbow';
let isInterpolated = true;
let showCrosshairs = true;
let isMsxEnabled = false;
let isMirrored = false;
let rotationAngle = 0; // 0, 90, 180, 270
let isFrozen = false;
let soundEnabled = true;

let emissivity = 0.98;
let isothermThreshold = 38.0;
let refreshFps = 15;
let isManualRange = false;
let manualMin = 20.0;
let manualMax = 45.0;

// Yakınlaştırma ve Kaydırma (Zoom & Pan)
let zoomLevel = 1.0;
let panX = 0;
let panY = 0;
let isDragging = false;
let dragStartX = 0;
let dragStartY = 0;

// Ölçüm Aracı Modu: 'inspect' | 'boxRoi' | 'lineProfile' | 'spotMeter'
let activeTool = 'inspect';
let currentBoxRoi = null;      // { x0, y0, x1, y1 }
let isDrawingRoi = false;
let currentLineProfile = null; // { x0, y0, x1, y1 }
let isDrawingLine = false;
let spotMeters = [];           // Array of { x, y, temp, id }

// Medya Kaydı
let mediaRecorder = null;
let recordedChunks = [];
let isRecording = false;

// Bağlantı ve İletişim
let activeSource = 'mock'; // 'mock' | 'wifi' | 'serial'
let wifiIp = '192.168.4.1';
let serialPort = null;
let serialReader = null;
let pollTimer = null;

// Son termal kare
let latestFrame = {
    rows: ROWS,
    cols: COLS,
    min: 21.5,
    max: 37.8,
    mean: 23.4,
    hx: 16,
    hy: 12,
    cx: 2,
    cy: 2,
    alert: false,
    data: new Float32Array(ROWS * COLS)
};

// =============================================================================
// Renk Paletleri (Lookup Tables)
// =============================================================================
const Palettes = {
    ironbow: (t) => {
        let r = 0, g = 0, b = 0;
        if (t < 0.25) {
            let k = t / 0.25;
            r = Math.floor(64 * k); g = 0; b = Math.floor(128 + 127 * k);
        } else if (t < 0.5) {
            let k = (t - 0.25) / 0.25;
            r = Math.floor(64 + 191 * k); g = Math.floor(32 * k); b = Math.floor(255 * (1 - k));
        } else if (t < 0.75) {
            let k = (t - 0.5) / 0.25;
            r = 255; g = Math.floor(32 + 180 * k); b = 0;
        } else {
            let k = (t - 0.75) / 0.25;
            r = 255; g = Math.floor(212 + 43 * k); b = Math.floor(255 * k);
        }
        return [r, g, b];
    },
    turbo: (t) => {
        let r = Math.sin(t * Math.PI - Math.PI / 2) * 127 + 128;
        let g = Math.sin(t * Math.PI) * 255;
        let b = Math.cos(t * Math.PI - Math.PI / 2) * 127 + 128;
        return [Math.max(0, Math.min(255, Math.floor(r))),
                Math.max(0, Math.min(255, Math.floor(g))),
                Math.max(0, Math.min(255, Math.floor(b)))];
    },
    jet: (t) => {
        let r = Math.min(Math.max(1.5 - Math.abs(4 * t - 3), 0), 1) * 255;
        let g = Math.min(Math.max(1.5 - Math.abs(4 * t - 2), 0), 1) * 255;
        let b = Math.min(Math.max(1.5 - Math.abs(4 * t - 1), 0), 1) * 255;
        return [Math.floor(r), Math.floor(g), Math.floor(b)];
    },
    whitehot: (t) => { let v = Math.floor(t * 255); return [v, v, v]; },
    blackhot: (t) => { let v = Math.floor((1 - t) * 255); return [v, v, v]; }
};

// =============================================================================
// Canvas & Render Motoru
// =============================================================================
const canvasWrapper = document.getElementById('canvasWrapper');
const thermalCanvas = document.getElementById('thermalCanvas');
const thermalCtx = thermalCanvas.getContext('2d', { alpha: false });
const overlayCanvas = document.getElementById('overlayCanvas');
const overlayCtx = overlayCanvas.getContext('2d');
const lineProfileCanvas = document.getElementById('lineProfileCanvas');
const lineProfileCtx = lineProfileCanvas.getContext('2d');

// Web Audio API ile Sesli Alarm
let audioCtx = null;
function playAlarmBeep() {
    if (!soundEnabled) return;
    try {
        if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
        const osc = audioCtx.createOscillator();
        const gain = audioCtx.createGain();
        osc.type = 'sine';
        osc.frequency.setValueAtTime(880, audioCtx.currentTime); // 880 Hz A5 sesi
        gain.gain.setValueAtTime(0.15, audioCtx.currentTime);
        gain.gain.exponentialRampToValueAtTime(0.01, audioCtx.currentTime + 0.25);
        osc.connect(gain);
        gain.connect(audioCtx.destination);
        osc.start();
        osc.stop(audioCtx.currentTime + 0.25);
    } catch (e) {}
}

function renderThermalMap(frame) {
    if (isFrozen) return;

    const cw = thermalCanvas.width;
    const ch = thermalCanvas.height;
    const imgData = thermalCtx.createImageData(cw, ch);
    const buf = imgData.data;

    let minT = isManualRange ? manualMin : frame.min;
    let maxT = isManualRange ? manualMax : frame.max;
    if (maxT <= minT) maxT = minT + 0.5;
    const range = maxT - minT;

    const lutFunc = Palettes[currentPalette] || Palettes.ironbow;

    // Emissivity telafisi çarpanı (Yaklaşık Stefan-Boltzmann 4. kök telafisi)
    const emissComp = 1.0 / Math.pow(emissivity, 0.25);

    // Zoom & Pan Dönüşüm Katsayıları
    const viewWidthCols = (COLS - 1) / zoomLevel;
    const viewHeightRows = (ROWS - 1) / zoomLevel;

    const startCol = Math.max(0, Math.min(COLS - 1 - viewWidthCols, (COLS - 1 - viewWidthCols) / 2 - (panX / cw) * viewWidthCols));
    const startRow = Math.max(0, Math.min(ROWS - 1 - viewHeightRows, (ROWS - 1 - viewHeightRows) / 2 - (panY / ch) * viewHeightRows));

    const stepCol = viewWidthCols / cw;
    const stepRow = viewHeightRows / ch;

    // 1. Termal Piksel İnterpolasyonu
    for (let py = 0; py < ch; ++py) {
        let gy = startRow + py * stepRow;
        if (rotationAngle === 180) gy = startRow + (ch - 1 - py) * stepRow;
        const y0 = Math.floor(gy);
        const y1 = Math.min(y0 + 1, ROWS - 1);
        const dy = gy - y0;

        for (let px = 0; px < cw; ++px) {
            let gx = startCol + px * stepCol;
            if (isMirrored) gx = startCol + (cw - 1 - px) * stepCol;
            const x0 = Math.floor(gx);
            const x1 = Math.min(x0 + 1, COLS - 1);
            const dx = gx - x0;

            let temp = 0;
            if (isInterpolated) {
                const v00 = frame.data[y0 * COLS + x0];
                const v10 = frame.data[y0 * COLS + x1];
                const v01 = frame.data[y1 * COLS + x0];
                const v11 = frame.data[y1 * COLS + x1];

                temp = (1 - dx) * (1 - dy) * v00 +
                       dx * (1 - dy) * v10 +
                       (1 - dx) * dy * v01 +
                       dx * dy * v11;
            } else {
                temp = frame.data[Math.floor(gy) * COLS + Math.floor(gx)];
            }

            temp *= emissComp;

            let norm = (temp - minT) / range;
            norm = Math.max(0, Math.min(1, norm));
            const [r, g, b] = lutFunc(norm);

            const idx = (py * cw + px) * 4;

            // İzoterm Alarmı (Kırmızı Parlama)
            if (temp >= isothermThreshold) {
                buf[idx]     = 255;
                buf[idx + 1] = Math.floor(g * 0.25);
                buf[idx + 2] = Math.floor(b * 0.25);
            } else {
                buf[idx]     = r;
                buf[idx + 1] = g;
                buf[idx + 2] = b;
            }
            buf[idx + 3] = 255;
        }
    }

    // 2. MSX Kenar Vurgulama (Sobel Gradient Filtresi)
    if (isMsxEnabled) {
        applyMsxEdges(buf, cw, ch);
    }

    thermalCtx.putImageData(imgData, 0, 0);

    // 3. Çizim ve Ölçüm Katmanı (Overlay)
    renderOverlay(frame, startCol, startRow, viewWidthCols, viewHeightRows);

    // Sesli Alarm Kontrolü
    if (frame.max >= isothermThreshold && Math.random() < 0.1) {
        playAlarmBeep();
    }
}

function applyMsxEdges(buf, w, h) {
    for (let y = 1; y < h - 1; y += 2) {
        for (let x = 1; x < w - 1; x += 2) {
            const idx = (y * w + x) * 4;
            const diffX = Math.abs(buf[idx] - buf[idx + 8]);
            const diffY = Math.abs(buf[idx] - buf[idx + w * 8]);
            const edge = diffX + diffY;

            if (edge > 45) {
                buf[idx]     = Math.min(255, buf[idx] + 60);
                buf[idx + 1] = Math.min(255, buf[idx + 1] + 60);
                buf[idx + 2] = Math.min(255, buf[idx + 2] + 60);
            }
        }
    }
}

function renderOverlay(frame, startCol, startRow, viewW, viewH) {
    const cw = overlayCanvas.width;
    const ch = overlayCanvas.height;
    overlayCtx.clearRect(0, 0, cw, ch);

    // Hotspot & Coldspot Çaprazları
    if (showCrosshairs) {
        drawCrosshairOnOverlay(frame.hx, frame.hy, '#ef4444', '▲', startCol, startRow, viewW, viewH);
        drawCrosshairOnOverlay(frame.cx, frame.cy, '#3b82f6', '▼', startCol, startRow, viewW, viewH);

        // Rozetleri yerleştir
        const hx_scr = ((frame.hx - startCol) / viewW) * cw;
        const hy_scr = ((frame.hy - startRow) / viewH) * ch;
        const hotBadge = document.getElementById('hotspotBadge');
        if (hx_scr >= 0 && hx_scr <= cw && hy_scr >= 0 && hy_scr <= ch) {
            hotBadge.style.display = 'block';
            hotBadge.style.left = `${(hx_scr / cw) * 100}%`;
            hotBadge.style.top  = `${(hy_scr / ch) * 100}%`;
            document.getElementById('hotspotTemp').textContent = `${frame.max.toFixed(1)}°C`;
        } else {
            hotBadge.style.display = 'none';
        }

        const cx_scr = ((frame.cx - startCol) / viewW) * cw;
        const cy_scr = ((frame.cy - startRow) / viewH) * ch;
        const coldBadge = document.getElementById('coldspotBadge');
        if (cx_scr >= 0 && cx_scr <= cw && cy_scr >= 0 && cy_scr <= ch) {
            coldBadge.style.display = 'block';
            coldBadge.style.left = `${(cx_scr / cw) * 100}%`;
            coldBadge.style.top  = `${(cy_scr / ch) * 100}%`;
            document.getElementById('coldspotTemp').textContent = `${frame.min.toFixed(1)}°C`;
        } else {
            coldBadge.style.display = 'none';
        }
    }

    // Box ROI Alanı Çizimi
    if (currentBoxRoi) {
        const x_scr0 = ((currentBoxRoi.x0 - startCol) / viewW) * cw;
        const y_scr0 = ((currentBoxRoi.y0 - startRow) / viewH) * ch;
        const x_scr1 = ((currentBoxRoi.x1 - startCol) / viewW) * cw;
        const y_scr1 = ((currentBoxRoi.y1 - startRow) / viewH) * ch;

        const bx = Math.min(x_scr0, x_scr1);
        const by = Math.min(y_scr0, y_scr1);
        const bw = Math.abs(x_scr1 - x_scr0);
        const bh = Math.abs(y_scr1 - y_scr0);

        overlayCtx.strokeStyle = '#06b6d4';
        overlayCtx.lineWidth = 2;
        overlayCtx.setLineDash([4, 4]);
        overlayCtx.strokeRect(bx, by, bw, bh);
        overlayCtx.setLineDash([]);
        overlayCtx.fillStyle = 'rgba(6, 182, 212, 0.15)';
        overlayCtx.fillRect(bx, by, bw, bh);

        // ROI İstatistiklerini Hesapla
        computeRoiStats(frame, currentBoxRoi);
    }

    // Çizgi Profili Çizimi
    if (currentLineProfile) {
        const lx0 = ((currentLineProfile.x0 - startCol) / viewW) * cw;
        const ly0 = ((currentLineProfile.y0 - startRow) / viewH) * ch;
        const lx1 = ((currentLineProfile.x1 - startCol) / viewW) * cw;
        const ly1 = ((currentLineProfile.y1 - startRow) / viewH) * ch;

        overlayCtx.strokeStyle = '#f59e0b';
        overlayCtx.lineWidth = 2;
        overlayCtx.beginPath();
        overlayCtx.moveTo(lx0, ly0);
        overlayCtx.lineTo(lx1, ly1);
        overlayCtx.stroke();

        // Uç Noktaları
        overlayCtx.fillStyle = '#f59e0b';
        overlayCtx.beginPath(); overlayCtx.arc(lx0, ly0, 4, 0, Math.PI * 2); overlayCtx.fill();
        overlayCtx.beginPath(); overlayCtx.arc(lx1, ly1, 4, 0, Math.PI * 2); overlayCtx.fill();

        renderLineProfileGraph(frame, currentLineProfile);
    }

    // Çoklu Spot Noktaları Çizimi
    spotMeters.forEach((spot, idx) => {
        const sx = ((spot.x - startCol) / viewW) * cw;
        const sy = ((spot.y - startRow) / viewH) * ch;

        overlayCtx.fillStyle = '#10b981';
        overlayCtx.beginPath();
        overlayCtx.arc(sx, sy, 5, 0, Math.PI * 2);
        overlayCtx.fill();
        overlayCtx.strokeStyle = '#fff';
        overlayCtx.lineWidth = 1.5;
        overlayCtx.stroke();

        overlayCtx.fillStyle = '#fff';
        overlayCtx.font = 'bold 11px sans-serif';
        overlayCtx.fillText(`P${idx + 1}: ${spot.temp.toFixed(1)}°C`, sx + 8, sy - 4);
    });
}

function drawCrosshairOnOverlay(col, row, color, symbol, startCol, startRow, viewW, viewH) {
    const cw = overlayCanvas.width;
    const ch = overlayCanvas.height;
    const px = ((col - startCol) / viewW) * cw;
    const py = ((row - startRow) / viewH) * ch;

    overlayCtx.lineWidth = 2;
    overlayCtx.strokeStyle = color;
    overlayCtx.beginPath();
    overlayCtx.arc(px, py, 7, 0, Math.PI * 2);
    overlayCtx.moveTo(px - 12, py); overlayCtx.lineTo(px + 12, py);
    overlayCtx.moveTo(px, py - 12); overlayCtx.lineTo(px, py + 12);
    overlayCtx.stroke();
}

function computeRoiStats(frame, roi) {
    const c0 = Math.max(0, Math.min(COLS - 1, Math.floor(Math.min(roi.x0, roi.x1))));
    const c1 = Math.max(0, Math.min(COLS - 1, Math.ceil(Math.max(roi.x0, roi.x1))));
    const r0 = Math.max(0, Math.min(ROWS - 1, Math.floor(Math.min(roi.y0, roi.y1))));
    const r1 = Math.max(0, Math.min(ROWS - 1, Math.ceil(Math.max(roi.y0, roi.y1))));

    let min = 1000, max = -1000, sum = 0, count = 0;
    for (let r = r0; r <= r1; ++r) {
        for (let c = c0; c <= c1; ++c) {
            const val = frame.data[r * COLS + c];
            if (val < min) min = val;
            if (val > max) max = val;
            sum += val;
            count++;
        }
    }

    if (count > 0) {
        document.getElementById('panelBoxRoi').style.display = 'flex';
        document.getElementById('roiMax').textContent = `${max.toFixed(1)}°C`;
        document.getElementById('roiMin').textContent = `${min.toFixed(1)}°C`;
        document.getElementById('roiMean').textContent = `${(sum / count).toFixed(1)}°C`;
        document.getElementById('roiDelta').textContent = `${(max - min).toFixed(1)}°C`;
    }
}

function renderLineProfileGraph(frame, line) {
    document.getElementById('panelLineProfile').style.display = 'flex';
    const gw = lineProfileCanvas.width;
    const gh = lineProfileCanvas.height;
    lineProfileCtx.clearRect(0, 0, gw, gh);

    // Çizgi boyu 30 örnek nokta al
    const numSamples = 30;
    const samples = [];
    let minT = 1000, maxT = -1000;

    for (let i = 0; i <= numSamples; ++i) {
        const t = i / numSamples;
        const c = Math.max(0, Math.min(COLS - 1, Math.round(line.x0 + t * (line.x1 - line.x0))));
        const r = Math.max(0, Math.min(ROWS - 1, Math.round(line.y0 + t * (line.y1 - line.y0))));
        const val = frame.data[r * COLS + c];
        samples.push(val);
        if (val < minT) minT = val;
        if (val > maxT) maxT = val;
    }

    const range = Math.max(0.5, maxT - minT);

    // Izgara çizgileri
    lineProfileCtx.strokeStyle = '#22324d';
    lineProfileCtx.lineWidth = 1;
    lineProfileCtx.beginPath();
    lineProfileCtx.moveTo(0, gh / 2); lineProfileCtx.lineTo(gw, gh / 2);
    lineProfileCtx.stroke();

    // Çizgi Grafiği
    lineProfileCtx.strokeStyle = '#f59e0b';
    lineProfileCtx.lineWidth = 2;
    lineProfileCtx.beginPath();
    for (let i = 0; i <= numSamples; ++i) {
        const gx = (i / numSamples) * gw;
        const gy = gh - ((samples[i] - minT) / range) * (gh - 16) - 8;
        if (i === 0) lineProfileCtx.moveTo(gx, gy);
        else lineProfileCtx.lineTo(gx, gy);
    }
    lineProfileCtx.stroke();

    // Yazılar
    lineProfileCtx.fillStyle = '#94a3b8';
    lineProfileCtx.font = '9px sans-serif';
    lineProfileCtx.fillText(`Max: ${maxT.toFixed(1)}°C`, 4, 12);
    lineProfileCtx.fillText(`Min: ${minT.toFixed(1)}°C`, 4, gh - 4);
}

// =============================================================================
// UI Güncellemeleri & Renk Skalası
// =============================================================================
function updateUiElements(frame) {
    document.getElementById('valMaxTemp').innerHTML = `${frame.max.toFixed(1)} <small>°C</small>`;
    document.getElementById('valMeanTemp').innerHTML = `${frame.mean.toFixed(1)} <small>°C</small>`;
    document.getElementById('valMinTemp').innerHTML = `${frame.min.toFixed(1)} <small>°C</small>`;

    document.getElementById('posHotspot').textContent = `X: ${frame.hx} | Y: ${frame.hy}`;
    document.getElementById('posColdspot').textContent = `X: ${frame.cx} | Y: ${frame.cy}`;

    document.getElementById('colorbarMin').textContent = `${(isManualRange ? manualMin : frame.min).toFixed(0)}°C`;
    document.getElementById('colorbarMax').textContent = `${(isManualRange ? manualMax : frame.max).toFixed(0)}°C`;

    const alertBanner = document.getElementById('alertBanner');
    if (frame.max >= isothermThreshold) {
        alertBanner.style.display = 'flex';
        document.getElementById('alertMsg').textContent = `Sıcaklık ${frame.max.toFixed(1)}°C eşiğini aştı!`;
    } else {
        alertBanner.style.display = 'none';
    }
}

function updateColorbarGradient() {
    const bar = document.getElementById('colorbarGradient');
    const lutFunc = Palettes[currentPalette] || Palettes.ironbow;
    const stops = [];
    for (let i = 0; i <= 10; ++i) {
        const t = i / 10;
        const [r, g, b] = lutFunc(t);
        stops.push(`rgb(${r},${g},${b}) ${t * 100}%`);
    }
    bar.style.background = `linear-gradient(to right, ${stops.join(', ')})`;
}

// =============================================================================
// Simülatör ve Canlı Veri Akışı
// =============================================================================
let mockTargetX = 16.0;
let mockTargetY = 12.0;
let mockSpeedX = 0.45;
let mockSpeedY = 0.30;
let mockAngle = 0;

function stepMockSimulator() {
    if (isFrozen) return;

    mockTargetX += mockSpeedX;
    mockTargetY += mockSpeedY;

    if (mockTargetX <= 4 || mockTargetX >= COLS - 5) mockSpeedX = -mockSpeedX;
    if (mockTargetY <= 4 || mockTargetY >= ROWS - 5) mockSpeedY = -mockSpeedY;

    mockAngle += 0.05;
    const ambient = 22.5 + 0.4 * Math.sin(mockAngle * 0.2);

    let maxT = -1000, minT = 1000, sumT = 0;
    let hx = 0, hy = 0, cx = 0, cy = 0;

    for (let r = 0; r < ROWS; ++r) {
        for (let c = 0; c < COLS; ++c) {
            const d1 = (c - mockTargetX) ** 2 + (r - mockTargetY) ** 2;
            const heat1 = 14.5 * Math.exp(-d1 / (2 * 2.8 * 2.8)); // İnsan

            const d2 = (c - 7) ** 2 + (r - 18) ** 2;
            const heat2 = 23.5 * Math.exp(-d2 / (2 * 1.6 * 1.6)); // Çip

            const noise = (Math.random() - 0.5) * 0.2;
            const val = ambient + heat1 + heat2 + noise;

            latestFrame.data[r * COLS + c] = val;
            sumT += val;

            if (val > maxT) { maxT = val; hx = c; hy = r; }
            if (val < minT) { minT = val; cx = c; cy = r; }
        }
    }

    latestFrame.min = minT;
    latestFrame.max = maxT;
    latestFrame.mean = sumT / (ROWS * COLS);
    latestFrame.hx = hx;
    latestFrame.hy = hy;
    latestFrame.cx = cx;
    latestFrame.cy = cy;

    // Spot noktalarını güncelle
    spotMeters.forEach(s => {
        s.temp = latestFrame.data[s.y * COLS + s.x];
    });
    updateSpotList();

    // Telemetri
    document.getElementById('telemRoll').textContent = `${(5.2 * Math.sin(mockAngle)).toFixed(1)}°`;
    document.getElementById('telemPitch').textContent = `${(3.1 * Math.cos(mockAngle * 0.8)).toFixed(1)}°`;
    document.getElementById('telemNorm').textContent = `${(9.81 + 0.1 * Math.sin(mockAngle)).toFixed(2)} m/s²`;

    renderThermalMap(latestFrame);
    updateUiElements(latestFrame);
}

// =============================================================================
// Fotoğraf (Snapshot), Video Kayıt & CSV Dışa Aktarım
// =============================================================================
function takeSnapshot() {
    // Birleşik yüksek çözünürlüklü canvas oluştur
    const snapCanvas = document.createElement('canvas');
    snapCanvas.width = 640;
    snapCanvas.height = 520;
    const sCtx = snapCanvas.getContext('2d');

    // 1. Termal ve Overlay Çizimlerini Kopyala
    sCtx.drawImage(thermalCanvas, 0, 0);
    sCtx.drawImage(overlayCanvas, 0, 0);

    // 2. Alt Bilgi Çubuğu ve Filigran Ekle
    sCtx.fillStyle = '#090d16';
    sCtx.fillRect(0, 480, 640, 40);
    sCtx.fillStyle = '#38bdf8';
    sCtx.font = 'bold 12px sans-serif';
    sCtx.fillText('ESP32 THERMAL-VISION PRO v2.4', 12, 504);

    sCtx.fillStyle = '#f8fafc';
    sCtx.font = '11px sans-serif';
    const dateStr = new Date().toLocaleString('tr-TR');
    sCtx.fillText(`Tarih: ${dateStr} | Max: ${latestFrame.max.toFixed(1)}°C | Min: ${latestFrame.min.toFixed(1)}°C`, 240, 504);

    const a = document.createElement('a');
    a.download = `Termal_Goruntu_${Date.now()}.png`;
    a.href = snapCanvas.toDataURL('image/png');
    a.click();
}

function toggleVideoRecord() {
    const btn = document.getElementById('btnRecordVideo');
    const badge = document.getElementById('recordingBadge');

    if (!isRecording) {
        // Kaydı Başlat
        const stream = thermalCanvas.captureStream(20);
        recordedChunks = [];
        mediaRecorder = new MediaRecorder(stream, { mimeType: 'video/webm' });

        mediaRecorder.ondataavailable = (e) => {
            if (e.data.size > 0) recordedChunks.push(e.data);
        };

        mediaRecorder.onstop = () => {
            const blob = new Blob(recordedChunks, { type: 'video/webm' });
            const url = URL.createObjectURL(blob);
            const a = document.createElement('a');
            a.download = `Termal_Video_${Date.now()}.webm`;
            a.href = url;
            a.click();
            URL.revokeObjectURL(url);
        };

        mediaRecorder.start();
        isRecording = true;
        btn.textContent = '⏹️ Kaydı Durdur (WebM)';
        badge.style.display = 'block';
    } else {
        // Kaydı Durdur
        mediaRecorder.stop();
        isRecording = false;
        btn.textContent = '🎥 Video Kaydet (WebM)';
        badge.style.display = 'none';
    }
}

function exportCsvMatrix() {
    let csv = "Row/Col;" + Array.from({ length: COLS }, (_, i) => `Col_${i}`).join(";") + "\n";
    for (let r = 0; r < ROWS; ++r) {
        let rowStr = `Row_${r};`;
        for (let c = 0; c < COLS; ++c) {
            rowStr += latestFrame.data[r * COLS + c].toFixed(2) + (c === COLS - 1 ? "" : ";");
        }
        csv += rowStr + "\n";
    }

    const blob = new Blob([csv], { type: 'text/csv;charset=utf-8;' });
    const a = document.createElement('a');
    a.download = `Termal_Matris_768Piksel_${Date.now()}.csv`;
    a.href = URL.createObjectURL(blob);
    a.click();
}

// =============================================================================
// İnteraktif Olaylar ve Dinleyiciler
// =============================================================================
function initEventListeners() {
    // Araç Çubuğu Seçimleri
    const toolBtns = document.querySelectorAll('.tool-btn');
    function selectTool(id, name) {
        toolBtns.forEach(b => b.classList.remove('active'));
        const btn = document.getElementById(id);
        if (btn) btn.classList.add('active');
        activeTool = name;
    }

    document.getElementById('toolInspect').addEventListener('click', () => selectTool('toolInspect', 'inspect'));
    document.getElementById('toolBoxRoi').addEventListener('click', () => selectTool('toolBoxRoi', 'boxRoi'));
    document.getElementById('toolLineProfile').addEventListener('click', () => selectTool('toolLineProfile', 'lineProfile'));
    document.getElementById('toolSpotMeter').addEventListener('click', () => selectTool('toolSpotMeter', 'spotMeter'));

    document.getElementById('btnToggleMsx').addEventListener('click', (e) => {
        isMsxEnabled = !isMsxEnabled;
        e.target.classList.toggle('active', isMsxEnabled);
        renderThermalMap(latestFrame);
    });

    document.getElementById('btnToggleMirror').addEventListener('click', (e) => {
        isMirrored = !isMirrored;
        e.target.classList.toggle('active', isMirrored);
        renderThermalMap(latestFrame);
    });

    document.getElementById('btnToggleRotate').addEventListener('click', () => {
        rotationAngle = (rotationAngle + 90) % 360;
        renderThermalMap(latestFrame);
    });

    document.getElementById('btnFreeze').addEventListener('click', () => {
        isFrozen = !isFrozen;
        document.getElementById('freezeBadge').style.display = isFrozen ? 'block' : 'none';
        document.getElementById('btnFreeze').textContent = isFrozen ? '▶️ Devam Et' : '❄️ Dondur';
    });

    document.getElementById('btnClearTools').addEventListener('click', () => {
        currentBoxRoi = null;
        currentLineProfile = null;
        spotMeters = [];
        document.getElementById('panelBoxRoi').style.display = 'none';
        document.getElementById('panelLineProfile').style.display = 'none';
        document.getElementById('panelSpotMeters').style.display = 'none';
        renderThermalMap(latestFrame);
    });

    // Zoom Kontrolleri
    document.getElementById('btnZoomIn').addEventListener('click', () => {
        zoomLevel = Math.min(8.0, zoomLevel + 0.5);
        document.getElementById('lblZoomLevel').textContent = `${zoomLevel.toFixed(1)}x`;
        renderThermalMap(latestFrame);
    });

    document.getElementById('btnZoomOut').addEventListener('click', () => {
        zoomLevel = Math.max(1.0, zoomLevel - 0.5);
        if (zoomLevel === 1.0) { panX = 0; panY = 0; }
        document.getElementById('lblZoomLevel').textContent = `${zoomLevel.toFixed(1)}x`;
        renderThermalMap(latestFrame);
    });

    document.getElementById('btnZoomReset').addEventListener('click', () => {
        zoomLevel = 1.0;
        panX = 0;
        panY = 0;
        document.getElementById('lblZoomLevel').textContent = '1.0x';
        renderThermalMap(latestFrame);
    });

    // Mouse Wheel ile Yakınlaştırma
    canvasWrapper.addEventListener('wheel', (e) => {
        e.preventDefault();
        if (e.deltaY < 0) {
            zoomLevel = Math.min(8.0, zoomLevel + 0.25);
        } else {
            zoomLevel = Math.max(1.0, zoomLevel - 0.25);
            if (zoomLevel === 1.0) { panX = 0; panY = 0; }
        }
        document.getElementById('lblZoomLevel').textContent = `${zoomLevel.toFixed(1)}x`;
        renderThermalMap(latestFrame);
    }, { passive: false });

    // Canvas İnteraktif Fare / Dokunma Çizimleri
    function getMatrixCoords(e) {
        const rect = canvasWrapper.getBoundingClientRect();
        const clientX = e.touches ? e.touches[0].clientX : e.clientX;
        const clientY = e.touches ? e.touches[0].clientY : e.clientY;

        const px = clientX - rect.left;
        const py = clientY - rect.top;

        const cw = overlayCanvas.width;
        const ch = overlayCanvas.height;

        const viewW = (COLS - 1) / zoomLevel;
        const viewH = (ROWS - 1) / zoomLevel;

        const startCol = Math.max(0, Math.min(COLS - 1 - viewW, (COLS - 1 - viewW) / 2 - (panX / cw) * viewW));
        const startRow = Math.max(0, Math.min(ROWS - 1 - viewH, (ROWS - 1 - viewH) / 2 - (panY / ch) * viewH));

        const col = startCol + (px / cw) * viewW;
        const row = startRow + (py / ch) * viewH;

        return { col, row, px, py };
    }

    canvasWrapper.addEventListener('mousedown', (e) => {
        const { col, row, px, py } = getMatrixCoords(e);

        if (e.button === 1 || (e.button === 0 && e.shiftKey) || (zoomLevel > 1.0 && e.altKey)) {
            // Pan Modu
            isDragging = true;
            dragStartX = px - panX;
            dragStartY = py - panY;
            return;
        }

        if (activeTool === 'boxRoi') {
            isDrawingRoi = true;
            currentBoxRoi = { x0: col, y0: row, x1: col, y1: row };
        } else if (activeTool === 'lineProfile') {
            isDrawingLine = true;
            currentLineProfile = { x0: col, y0: row, x1: col, y1: row };
        } else if (activeTool === 'spotMeter') {
            if (spotMeters.length < 5) {
                const cInt = Math.max(0, Math.min(COLS - 1, Math.round(col)));
                const rInt = Math.max(0, Math.min(ROWS - 1, Math.round(row)));
                spotMeters.push({
                    x: cInt,
                    y: rInt,
                    temp: latestFrame.data[rInt * COLS + cInt],
                    id: Date.now()
                });
                updateSpotList();
                renderThermalMap(latestFrame);
            }
        }
    });

    canvasWrapper.addEventListener('mousemove', (e) => {
        const { col, row, px, py } = getMatrixCoords(e);

        if (isDragging) {
            panX = px - dragStartX;
            panY = py - dragStartY;
            renderThermalMap(latestFrame);
            return;
        }

        if (isDrawingRoi && currentBoxRoi) {
            currentBoxRoi.x1 = col;
            currentBoxRoi.y1 = row;
            renderThermalMap(latestFrame);
        } else if (isDrawingLine && currentLineProfile) {
            currentLineProfile.x1 = col;
            currentLineProfile.y1 = row;
            renderThermalMap(latestFrame);
        } else if (activeTool === 'inspect') {
            // Canlı Prob Rozeti
            const cInt = Math.max(0, Math.min(COLS - 1, Math.round(col)));
            const rInt = Math.max(0, Math.min(ROWS - 1, Math.round(row)));
            const temp = latestFrame.data[rInt * COLS + cInt];
            const pBadge = document.getElementById('probeBadge');
            pBadge.style.display = 'block';
            pBadge.style.left = `${(px / canvasWrapper.clientWidth) * 100}%`;
            pBadge.style.top  = `${(py / canvasWrapper.clientHeight) * 100}%`;
            document.getElementById('probeTemp').textContent = `[${cInt},${rInt}]: ${temp.toFixed(1)}°C`;
        }
    });

    window.addEventListener('mouseup', () => {
        isDragging = false;
        isDrawingRoi = false;
        isDrawingLine = false;
    });

    canvasWrapper.addEventListener('mouseleave', () => {
        document.getElementById('probeBadge').style.display = 'none';
    });

    // Aksiyon Butonları
    document.getElementById('btnSnapshot').addEventListener('click', takeSnapshot);
    document.getElementById('btnRecordVideo').addEventListener('click', toggleVideoRecord);
    document.getElementById('btnExportCsv').addEventListener('click', exportCsvMatrix);

    document.getElementById('btnFullscreen').addEventListener('click', () => {
        if (!document.fullscreenElement) {
            document.documentElement.requestFullscreen().catch(() => {});
        } else {
            document.exitFullscreen().catch(() => {});
        }
    });

    // Ayar Kontrolleri
    document.getElementById('paletteSelect').addEventListener('change', (e) => {
        currentPalette = e.target.value;
        updateColorbarGradient();
        renderThermalMap(latestFrame);
    });

    document.getElementById('emissivitySelect').addEventListener('change', (e) => {
        emissivity = parseFloat(e.target.value);
        document.getElementById('lblEmissivity').textContent = emissivity.toFixed(2);
        renderThermalMap(latestFrame);
    });

    document.getElementById('isothermRange').addEventListener('input', (e) => {
        isothermThreshold = parseFloat(e.target.value);
        document.getElementById('lblIsotherm').textContent = `${isothermThreshold.toFixed(1)}°C`;
        renderThermalMap(latestFrame);
    });

    document.getElementById('chkManualRange').addEventListener('change', (e) => {
        isManualRange = e.target.checked;
        document.getElementById('manualRangeControls').style.display = isManualRange ? 'block' : 'none';
        renderThermalMap(latestFrame);
    });

    document.getElementById('txtManualMin').addEventListener('change', (e) => {
        manualMin = parseFloat(e.target.value) || 20;
        renderThermalMap(latestFrame);
    });
    document.getElementById('txtManualMax').addEventListener('change', (e) => {
        manualMax = parseFloat(e.target.value) || 45;
        renderThermalMap(latestFrame);
    });

    document.getElementById('btnToggleSound').addEventListener('click', () => {
        soundEnabled = !soundEnabled;
        document.getElementById('btnToggleSound').textContent = soundEnabled ? '🔊' : '🔇';
    });

    document.getElementById('fpsSelect').addEventListener('change', (e) => {
        refreshFps = parseInt(e.target.value, 10);
        restartLoop();
    });

    // Modal
    document.getElementById('btnConnect').addEventListener('click', () => {
        document.getElementById('modalConnect').style.display = 'flex';
    });
    document.getElementById('btnCloseModal').addEventListener('click', () => {
        document.getElementById('modalConnect').style.display = 'none';
    });
    document.getElementById('btnSourceMock').addEventListener('click', () => {
        activeSource = 'mock';
        document.getElementById('modalConnect').style.display = 'none';
        restartLoop();
    });
    document.getElementById('btnSourceWifi').addEventListener('click', () => {
        wifiIp = document.getElementById('txtEspIp').value.trim() || '192.168.4.1';
        activeSource = 'wifi';
        document.getElementById('modalConnect').style.display = 'none';
        restartLoop();
    });
}

function updateSpotList() {
    const list = document.getElementById('spotList');
    const panel = document.getElementById('panelSpotMeters');
    const deltaBox = document.getElementById('deltaTBox');

    if (spotMeters.length === 0) {
        panel.style.display = 'none';
        return;
    }

    panel.style.display = 'flex';
    list.innerHTML = '';

    spotMeters.forEach((spot, idx) => {
        const row = document.createElement('div');
        row.className = 'spot-row';
        row.innerHTML = `
            <span>📍 Spot ${idx + 1} [${spot.x}, ${spot.y}]:</span>
            <strong>${spot.temp.toFixed(1)}°C</strong>
            <span class="spot-delete" data-idx="${idx}" title="Sil">✕</span>
        `;
        list.appendChild(row);
    });

    // Silme Butonları
    list.querySelectorAll('.spot-delete').forEach(btn => {
        btn.addEventListener('click', (e) => {
            const idx = parseInt(e.target.getAttribute('data-idx'), 10);
            spotMeters.splice(idx, 1);
            updateSpotList();
            renderThermalMap(latestFrame);
        });
    });

    // Delta-T (Spot 1 - Spot 2)
    if (spotMeters.length >= 2) {
        deltaBox.style.display = 'flex';
        const delta = Math.abs(spotMeters[0].temp - spotMeters[1].temp);
        document.getElementById('valDeltaT').textContent = `${delta.toFixed(1)}°C`;
    } else {
        deltaBox.style.display = 'none';
    }
}

async function fetchWifiFrame() {
    if (isFrozen) return;
    try {
        const res = await fetch(`http://${wifiIp}/api/thermal`, { cache: 'no-store' });
        if (!res.ok) throw new Error();
        const json = await res.json();
        latestFrame.min = json.min;
        latestFrame.max = json.max;
        latestFrame.mean = json.mean;
        latestFrame.hx = json.hx;
        latestFrame.hy = json.hy;
        latestFrame.cx = json.cx;
        latestFrame.cy = json.cy;
        for (let i = 0; i < json.data.length; ++i) {
            latestFrame.data[i] = json.data[i];
        }

        spotMeters.forEach(s => { s.temp = latestFrame.data[s.y * COLS + s.x]; });
        updateSpotList();

        renderThermalMap(latestFrame);
        updateUiElements(latestFrame);
    } catch (e) {}
}

function restartLoop() {
    if (pollTimer) clearInterval(pollTimer);
    const interval = Math.floor(1000 / refreshFps);
    if (activeSource === 'mock') {
        pollTimer = setInterval(stepMockSimulator, interval);
    } else if (activeSource === 'wifi') {
        pollTimer = setInterval(fetchWifiFrame, interval);
    }
}

window.addEventListener('DOMContentLoaded', () => {
    updateColorbarGradient();
    initEventListeners();
    restartLoop();
    setInterval(pollBatteryTelemetry, 1500);
    pollBatteryTelemetry();
});

let simulatedBattery = {
    voltage: 4.14,
    percentage: 93,
    is_charging: true,
    status: 'TP4056 Şarj Oluyor ⚡'
};

function updateBatteryUI(bat) {
    const headerPct = document.getElementById('headerBatPct');
    const headerVolt = document.getElementById('headerBatVolt');
    const headerFill = document.getElementById('headerBatFill');
    const headerBadge = document.getElementById('headerBattery');
    const valPct = document.getElementById('valBatPct');
    const valVolt = document.getElementById('valBatVolt');
    const valStatus = document.getElementById('valBatStatus');

    if (!headerPct) return;

    const pctText = (bat.is_charging ? '⚡ ' : '') + bat.percentage + '%';
    headerPct.textContent = pctText;
    if (headerVolt) headerVolt.textContent = bat.voltage.toFixed(2) + 'V';
    if (headerFill) headerFill.style.width = Math.min(100, Math.max(5, bat.percentage)) + '%';

    if (valPct) valPct.innerHTML = pctText + ` <small id="valBatVolt">${bat.voltage.toFixed(2)}V</small>`;
    if (valStatus) valStatus.textContent = bat.is_charging ? 'TP4056 Şarj Oluyor ⚡' : 'Pilde Çalışıyor 🔋';

    let color = '#10b981';
    if (bat.is_charging) {
        color = '#f59e0b';
        if (headerBadge) headerBadge.classList.add('charging-pulse');
    } else {
        if (headerBadge) headerBadge.classList.remove('charging-pulse');
        if (bat.percentage <= 20) color = '#ef4444';
        else if (bat.percentage <= 50) color = '#f59e0b';
    }

    if (headerFill) headerFill.style.backgroundColor = color;
    if (headerPct) headerPct.style.color = color;
    if (valStatus) valStatus.style.color = color;
}

async function pollBatteryTelemetry() {
    if (typeof activeSource !== 'undefined' && activeSource === 'wifi') {
        try {
            const res = await fetch(`http://${wifiIp}/api/battery`, { cache: 'no-store' });
            if (res.ok) {
                const b = await res.json();
                updateBatteryUI(b);
                return;
            }
        } catch (e) {}
    }
    // Mock simülasyonu
    let t = Date.now() / 1000;
    simulatedBattery.voltage = 4.12 + 0.05 * Math.sin(0.1 * t);
    simulatedBattery.percentage = Math.min(100, Math.max(0, Math.round(80 + ((simulatedBattery.voltage - 4.05) / 0.15) * 20)));
    simulatedBattery.is_charging = true;
    updateBatteryUI(simulatedBattery);
}
