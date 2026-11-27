#include "web/embedded_web_server.h"
#include <cstring>

#if !defined(ARDUINO)
    #include <iostream>
    #define F(x) x
    struct HostSerial {
        template<typename T> void print(T val) { std::cout << val; }
        template<typename T> void println(T val) { std::cout << val << "\n"; }
        void println() { std::cout << "\n"; }
        template<typename... Args> void printf(const char* fmt, Args... args) { ::printf(fmt, args...); }
    };
    static HostSerial Serial;
#endif

// =============================================================================
// Gömülü Minimal ve Bağımsız Mobil Uyumlu HTML Sayfası (PROGMEM)
// =============================================================================
#if defined(ARDUINO) && defined(ESP32)
static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=2,user-scalable=yes">
<title>ESP32 Pro Termal Kamera & Telemetri</title>
<style>
*{box-sizing:border-box}
body{margin:0;background:#090d16;color:#f8fafc;font-family:-apple-system,BlinkMacSystemFont,Segoe UI,Roboto,sans-serif;padding:6px;text-align:center;user-select:none;-webkit-user-select:none}
header{display:flex;justify-content:space-between;align-items:center;max-width:540px;margin:0 auto 6px auto;padding:4px 8px;background:#131c2e;border:1px solid #22324d;border-radius:8px}
h1{font-size:0.95rem;margin:0;color:#f8fafc;display:flex;align-items:center;gap:6px}
.badge{background:#ef4444;font-size:0.65rem;padding:2px 5px;border-radius:4px;font-weight:bold}
.bat-pill{display:flex;align-items:center;gap:6px;background:#0f291e;border:1px solid #10b981;border-radius:14px;padding:3px 8px;font-size:0.75rem;font-weight:bold;color:#34d399;cursor:pointer}
.bat-shell{width:22px;height:11px;border:1.5px solid #10b981;border-radius:2px;padding:1px;position:relative;display:inline-block}
.bat-shell:after{content:'';position:absolute;right:-3px;top:2px;width:2px;height:4px;background:#10b981;border-radius:0 1px 1px 0}
.bat-level{height:100%;background:#10b981;border-radius:1px;transition:width 0.3s;width:90%}
.charging-pulse{animation:batPulse 1.2s infinite}
@keyframes batPulse{0%,100%{opacity:1;filter:brightness(1.4)}50%{opacity:0.3;filter:brightness(0.7)}}

.ctrl-bar{display:flex;justify-content:center;gap:5px;max-width:540px;margin:0 auto 6px auto;flex-wrap:wrap}
.btn{background:#1e293b;color:#cbd5e1;border:1px solid #334155;padding:5px 10px;border-radius:6px;font-size:0.75rem;cursor:pointer;font-weight:600;transition:all 0.15s;display:inline-flex;align-items:center;gap:4px}
.btn:active,.btn.active{background:#3b82f6;color:#fff;border-color:#60a5fa}
.btn-warn{background:#78350f;border-color:#b45309;color:#fef3c7}

.pan-nav{display:flex;justify-content:center;align-items:center;gap:4px;max-width:540px;margin:0 auto 6px auto}
.pan-btn{width:32px;height:26px;background:#1e293b;border:1px solid #334155;color:#94a3b8;border-radius:4px;font-size:0.8rem;font-weight:bold;cursor:pointer;display:flex;align-items:center;justify-content:center}
.pan-btn:active{background:#3b82f6;color:#fff}

.canvas-box{position:relative;width:100%;max-width:540px;aspect-ratio:4/3;margin:0 auto;background:#000;border-radius:8px;overflow:hidden;border:1px solid #22324d;touch-action:none;cursor:default}
.canvas-box.can-drag{cursor:grab}
.canvas-box.is-dragging{cursor:grabbing}
canvas{width:100%;height:100%;image-rendering:auto;transform-origin:center center;pointer-events:none}

.zoom-overlay{position:absolute;bottom:8px;right:8px;display:flex;align-items:center;gap:4px;background:rgba(15,23,42,0.85);backdrop-filter:blur(4px);padding:4px 6px;border-radius:6px;border:1px solid #334155;z-index:10}
.zoom-btn{width:26px;height:26px;background:#1e293b;border:1px solid #475569;color:#fff;border-radius:4px;cursor:pointer;font-weight:bold;font-size:1rem;display:flex;align-items:center;justify-content:center}
.zoom-lvl{font-size:0.75rem;font-weight:bold;min-width:32px;color:#93c5fd}
.pan-hint{position:absolute;top:8px;left:8px;background:rgba(15,23,42,0.8);color:#93c5fd;font-size:0.65rem;padding:2px 6px;border-radius:4px;display:none;pointer-events:none}

.stats{display:flex;justify-content:center;flex-wrap:wrap;gap:6px;max-width:540px;margin:6px auto}
.card{background:#131c2e;border:1px solid #22324d;border-radius:6px;padding:6px 8px;min-width:75px;flex:1;max-width:120px}
.card span{font-size:0.6rem;color:#94a3b8;display:block}
.card strong{font-size:1.05rem;color:#f8fafc}
.hot strong{color:#ef4444}.cold strong{color:#3b82f6}
.bat-card{border-color:#10b981;background:#0f291e;cursor:pointer;transition:transform 0.1s}
.bat-card:active{transform:scale(0.98)}

.telem{margin-top:4px;font-size:0.68rem;color:#94a3b8}
</style>
</head>
<body>
<header>
  <h1><span>🔥</span> TERMAL KAMERA <span class="badge">24x32 IR</span></h1>
  <div class="bat-pill" id="headBatPill" onclick="toggleChargingMode()" title="Tıklayarak Şarj/Pil modunu değiştir">
    <div class="bat-shell" id="batShell"><div class="bat-level" id="batFill"></div></div>
    <span id="batPct">--%</span>
    <span id="batVolt" style="font-weight:normal;opacity:0.85">--.-V</span>
  </div>
</header>

<div class="ctrl-bar">
  <button class="btn" onclick="changeZoom(0.25)">🔍+ Yakınlaştır</button>
  <button class="btn" onclick="changeZoom(-0.25)">🔍- Uzaklaştır</button>
  <button class="btn" onclick="resetZoom()">⟲ Sıfırla (1.0x)</button>
  <button class="btn" onclick="cyclePalette()">🎨 Palet: <span id="palName">Ironbow</span></button>
  <button class="btn" id="btnFreeze" onclick="toggleFreeze()">⏸ Dondur</button>
</div>

<div class="pan-nav" id="panNav">
  <span style="font-size:0.68rem;color:#64748b;margin-right:4px">KAYDIR:</span>
  <button class="pan-btn" onclick="panBy(0, 25)" title="Yukarı">▲</button>
  <button class="pan-btn" onclick="panBy(25, 0)" title="Sola">◀</button>
  <button class="pan-btn" onclick="panBy(-25, 0)" title="Sağa">▶</button>
  <button class="pan-btn" onclick="panBy(0, -25)" title="Aşağı">▼</button>
  <button class="pan-btn" onclick="panReset()" title="Ortala" style="font-size:0.65rem">⊙</button>
</div>

<div class="canvas-box" id="cBox">
  <div class="pan-hint" id="panHint">✋ Kaydırmak için sürükleyin</div>
  <canvas id="c" width="320" height="240"></canvas>
  <div class="zoom-overlay">
    <button class="zoom-btn" onclick="changeZoom(-0.25)">−</button>
    <span class="zoom-lvl" id="lblZoom">1.0x</span>
    <button class="zoom-btn" onclick="changeZoom(0.25)">+</button>
  </div>
</div>

<div class="stats">
  <div class="card hot"><span>EN YÜKSEK (HOT)</span><strong id="maxT">--.-°C</strong></div>
  <div class="card"><span>ORTALAMA</span><strong id="avgT">--.-°C</strong></div>
  <div class="card cold"><span>EN DÜŞÜK (COLD)</span><strong id="minT">--.-°C</strong></div>
  <div class="card bat-card" id="cardBat">
    <span>TP4056 & BATARYA</span>
    <strong id="cardBatStatus" style="color:#10b981;font-size:0.95rem">--</strong>
    <span id="cardBatInfo" style="color:#a7f3d0">--.-V | --%</span>
    <div style="display:flex;gap:4px;margin-top:4px;justify-content:center">
      <button class="btn btn-sm" id="btnModeBat" onclick="setBatMode(0)">🔋 Pilde</button>
      <button class="btn btn-sm" id="btnModeChg" onclick="setBatMode(1)">⚡ Şarjda</button>
    </div>
  </div>
</div>

<div class="telem" id="telem">Bağlantı kuruluyor...</div>

<script>
const cv=document.getElementById('c'),cx=cv.getContext('2d'),R=24,C=32;
const cBox=document.getElementById('cBox'),panHint=document.getElementById('panHint');

// 1. Donanım Hızlandırmalı 32x24 Offscreen Canvas (60+ FPS Sıfır Gecikme)
const offCv=document.createElement('canvas');offCv.width=C;offCv.height=R;
const offCx=offCv.getContext('2d');
const imgData=offCx.createImageData(C,R);
const buf32=new Uint32Array(imgData.data.buffer);

// 2. Önceden Hesaplanmış 256-Renk Uint32 Palet Tabloları (Anında Palet Geçişi)
const palettes=['Ironbow','Turbo','Rainbow','Grayscale'];
let paletteIdx=0;
const luts={Ironbow:new Uint32Array(256),Turbo:new Uint32Array(256),Rainbow:new Uint32Array(256),Grayscale:new Uint32Array(256)};

for(let i=0;i<256;i++){
  const t=i/255.0;
  // Grayscale
  luts.Grayscale[i]=0xFF000000|(i<<16)|(i<<8)|i;

  // Ironbow
  let r=0,g=0,b=0;
  if(t<0.25){r=Math.floor(64*t*4);b=Math.floor(128+127*t*4);}
  else if(t<0.5){let k=(t-0.25)*4;r=Math.floor(64+191*k);g=Math.floor(32*k);b=Math.floor(255*(1-k));}
  else if(t<0.75){let k=(t-0.5)*4;r=255;g=Math.floor(32+180*k);}
  else{let k=(t-0.75)*4;r=255;g=Math.floor(212+43*k);b=Math.floor(255*k);}
  luts.Ironbow[i]=0xFF000000|(b<<16)|(g<<8)|r;

  // Turbo
  let tr=Math.floor(Math.max(0,Math.min(255,Math.sin(t*Math.PI*0.8)*255)));
  let tg=Math.floor(Math.max(0,Math.min(255,Math.sin(t*Math.PI)*255)));
  let tb=Math.floor(Math.max(0,Math.min(255,Math.cos(t*Math.PI*0.8)*255)));
  luts.Turbo[i]=0xFF000000|(tb<<16)|(tg<<8)|tr;

  // Rainbow
  let h=(1.0-t)*240.0;
  let ch=1,x=(1-Math.abs((h/60)%2-1));
  let r1=0,g1=0,b1=0;
  if(h<60){r1=ch;g1=x;}else if(h<120){r1=x;g1=ch;}else if(h<180){g1=ch;b1=x;}else if(h<240){g1=x;b1=ch;}
  luts.Rainbow[i]=0xFF000000|(Math.floor(b1*255)<<16)|(Math.floor(g1*255)<<8)|Math.floor(r1*255);
}

let curZoom=1.0,panX=0,panY=0,isFrozen=false;
let isDragging=false,startX=0,startY=0,initPanX=0,initPanY=0;

function clampPan(){
  if(curZoom<=1.0){panX=0;panY=0;return;}
  const maxPx=(cv.width*(curZoom-1))/(2*curZoom);
  const maxPy=(cv.height*(curZoom-1))/(2*curZoom);
  panX=Math.max(-maxPx,Math.min(maxPx,panX));
  panY=Math.max(-maxPy,Math.min(maxPy,panY));
}

function applyTransform(){
  document.getElementById('lblZoom').textContent=curZoom.toFixed(1)+'x';
  cv.style.transform=`scale(${curZoom}) translate(${panX}px, ${panY}px)`;
  if(curZoom>1.0){cBox.classList.add('can-drag');panHint.style.display='block';}
  else{cBox.classList.remove('can-drag');panHint.style.display='none';}
}

function changeZoom(delta){
  curZoom=Math.max(1.0,Math.min(4.0,parseFloat((curZoom+delta).toFixed(2))));
  clampPan();applyTransform();
}
function resetZoom(){curZoom=1.0;panX=0;panY=0;applyTransform();}
function panBy(dx,dy){if(curZoom<=1.0)changeZoom(0.5);panX+=dx/curZoom;panY+=dy/curZoom;clampPan();applyTransform();}
function panReset(){panX=0;panY=0;applyTransform();}

function getPos(e){
  if(e.touches&&e.touches.length>0)return{x:e.touches[0].clientX,y:e.touches[0].clientY};
  return{x:e.clientX,y:e.clientY};
}
function onDragStart(e){
  if(curZoom<=1.0)return;
  isDragging=true;cBox.classList.add('is-dragging');
  const p=getPos(e);startX=p.x;startY=p.y;initPanX=panX;initPanY=panY;
  if(e.cancelable&&e.type.startsWith('touch'))e.preventDefault();
}
function onDragMove(e){
  if(!isDragging||curZoom<=1.0)return;
  const p=getPos(e);
  panX=initPanX+(p.x-startX)/curZoom;
  panY=initPanY+(p.y-startY)/curZoom;
  clampPan();applyTransform();
  if(e.cancelable&&e.type.startsWith('touch'))e.preventDefault();
}
function onDragEnd(){isDragging=false;cBox.classList.remove('is-dragging');}

cBox.addEventListener('mousedown',onDragStart);
window.addEventListener('mousemove',onDragMove);
window.addEventListener('mouseup',onDragEnd);
cBox.addEventListener('touchstart',onDragStart,{passive:false});
window.addEventListener('touchmove',onDragMove,{passive:false});
window.addEventListener('touchend',onDragEnd);
window.addEventListener('touchcancel',onDragEnd);

function toggleFreeze(){
  isFrozen=!isFrozen;
  const b=document.getElementById('btnFreeze');
  b.textContent=isFrozen?'▶ Canlı':'⏸ Dondur';
  b.classList.toggle('btn-warn',isFrozen);
}
function cyclePalette(){
  paletteIdx=(paletteIdx+1)%palettes.length;
  document.getElementById('palName').textContent=palettes[paletteIdx];
}

async function setBatMode(mode){
  try{
    const res=await fetch('/api/battery?charging='+mode);
    const b=await res.json();
    renderBattery(b.voltage,b.percentage,b.is_charging,b.status);
  }catch(e){}
}

async function toggleChargingMode(){
  try{
    const res=await fetch('/api/battery?toggle=1');
    const b=await res.json();
    renderBattery(b.voltage,b.percentage,b.is_charging,b.status);
  }catch(e){}
}

function renderBattery(voltage,pct,isCharging,status){
  const pctEl=document.getElementById('batPct');
  const voltEl=document.getElementById('batVolt');
  const fillEl=document.getElementById('batFill');
  const shellEl=document.getElementById('batShell');
  const cardStat=document.getElementById('cardBatStatus');
  const cardInfo=document.getElementById('cardBatInfo');
  const btnBat=document.getElementById('btnModeBat');
  const btnChg=document.getElementById('btnModeChg');

  if(btnBat&&btnChg){
    if(isCharging){
      btnChg.classList.add('active');
      btnBat.classList.remove('active');
    }else{
      btnBat.classList.add('active');
      btnChg.classList.remove('active');
    }
  }
  
  pctEl.textContent=(isCharging?'⚡ ':'')+pct+'%';
  voltEl.textContent=voltage.toFixed(2)+'V';
  fillEl.style.width=Math.min(100,Math.max(6,pct))+'%';
  
  if(isCharging){
    pctEl.style.color='#f59e0b';
    fillEl.style.backgroundColor='#f59e0b';
    shellEl.style.borderColor='#f59e0b';
    fillEl.classList.add('charging-pulse');
    cardStat.textContent='⚡ ŞARJ OLUYOR';
    cardStat.style.color='#f59e0b';
    cardInfo.textContent=voltage.toFixed(2)+'V | %'+pct+' | TP4056 Aktif';
  }else{
    fillEl.classList.remove('charging-pulse');
    const col=pct>50?'#10b981':(pct>20?'#f59e0b':'#ef4444');
    pctEl.style.color=col;
    fillEl.style.backgroundColor=col;
    shellEl.style.borderColor=col;
    cardStat.textContent=pct>20?'PİLDE (DEŞARJ)':'DÜŞÜK PİL ⚠️';
    cardStat.style.color=col;
    cardInfo.textContent=voltage.toFixed(2)+'V | %'+pct+' | Pilde';
  }
}

async function loop(){
  if(!isFrozen){
    try{
      const res=await fetch('/api/thermal');
      const j=await res.json();
      document.getElementById('maxT').textContent=j.max.toFixed(1)+'°C';
      document.getElementById('avgT').textContent=j.mean.toFixed(1)+'°C';
      document.getElementById('minT').textContent=j.min.toFixed(1)+'°C';
      document.getElementById('telem').textContent='Kare: #'+j.idx+' | Sıcak: ['+j.hx+','+j.hy+'] | Soğuk: ['+j.cx+','+j.cy+']';
      
      // Tek HTTP isteğinde batarya telemetrisi (Sıfır ek yük, sıfır çakışma)
      if(j.bat){
        renderBattery(j.bat.v,j.bat.pct,j.bat.chg,j.bat.stat);
      }

      // 3. Işık Hızında Donanım Render (768 piksel flat Uint32 yazma)
      const d=j.data;
      const rng=Math.max(j.max-j.min,0.1);
      const scale=255.0/rng;
      const minT=j.min;
      const curLut=luts[palettes[paletteIdx]];

      for(let i=0;i<768;i++){
        let v=Math.floor((d[i]-minT)*scale);
        if(v<0)v=0;else if(v>255)v=255;
        buf32[i]=curLut[v];
      }
      offCx.putImageData(imgData,0,0);

      // 4. GPU Bilinear Büyütme (Native 60 FPS)
      cx.imageSmoothingEnabled=true;
      cx.drawImage(offCv,0,0,cv.width,cv.height);

      // Sıcak Nokta (Hotspot) Hedef İmleci
      const hpx=Math.floor((j.hx/(C-1))*cv.width);
      const hpy=Math.floor((j.hy/(R-1))*cv.height);
      cx.strokeStyle='#ef4444';cx.lineWidth=2;
      cx.beginPath();cx.arc(hpx,hpy,6,0,2*Math.PI);cx.stroke();
      cx.beginPath();cx.moveTo(hpx-9,hpy);cx.lineTo(hpx+9,hpy);cx.stroke();
      cx.beginPath();cx.moveTo(hpx,hpy-9);cx.lineTo(hpx,hpy+9);cx.stroke();

    }catch(e){}
  }
  setTimeout(loop, 60);
}
loop();
</script>
</body>
</html>
)rawliteral";
#endif

EmbeddedWebServerManager::EmbeddedWebServerManager()
    : _thermalMgr(nullptr),
      _stateEst(nullptr),
      _hwMgr(nullptr),
      _ssid("ESP32-Thermal-AHRS"),
      _password("22051806") {
    strncpy(_ipStr, "192.168.4.1", sizeof(_ipStr));
#if defined(ARDUINO) && defined(ESP32)
    _server = nullptr;
#endif
}

bool EmbeddedWebServerManager::begin(ThermalCameraManager* thermalMgr, StateEstimator* stateEst, HardwareManager* hwMgr) {
    _thermalMgr = thermalMgr;
    _stateEst = stateEst;
    _hwMgr = hwMgr;

#if defined(ARDUINO) && defined(ESP32)
    Serial.println(F("[WIFI] ESP32 Wi-Fi SoftAP Modu Başlatılıyor..."));
    WiFi.mode(WIFI_AP);
    bool apOk = WiFi.softAP(_ssid, _password);

    if (apOk) {
        IPAddress ip = WiFi.softAPIP();
        snprintf(_ipStr, sizeof(_ipStr), "%s", ip.toString().c_str());
        Serial.println(F("[OK]   Wi-Fi Erişim Noktası (SoftAP) Aktif!"));
        Serial.printf("       -> SSID    : %s\n", _ssid);
        Serial.printf("       -> Şifre   : %s\n", _password);
        Serial.printf("       -> Web URL : http://%s\n", _ipStr);
    } else {
        Serial.println(F("[FAIL] Wi-Fi SoftAP başlatılamadı!"));
        return false;
    }

    _server = new WebServer(80);
    setupRoutes();
    _server->begin();
    Serial.println(F("[OK]   Gömülü HTTP Web Sunucusu 80 portunda dinlemede."));
    return true;
#else
    Serial.printf("[HOST] Gömülü Web Sunucu Simülasyonu (SoftAP: %s, IP: %s)\n", _ssid, _ipStr);
    return true;
#endif
}

void EmbeddedWebServerManager::handleClient() {
#if defined(ARDUINO) && defined(ESP32)
    if (_server != nullptr) {
        _server->handleClient();
    }
#endif
}

#if defined(ARDUINO) && defined(ESP32)
void EmbeddedWebServerManager::setupRoutes() {
    _server->on("/", HTTP_GET, [this]() { handleRoot(); });
    _server->on("/api/thermal", HTTP_GET, [this]() { handleApiThermal(); });
    _server->on("/api/telemetry", HTTP_GET, [this]() { handleApiTelemetry(); });
    _server->on("/api/battery", HTTP_GET, [this]() { handleApiBattery(); });
    _server->onNotFound([this]() { handleNotFound(); });
}

void EmbeddedWebServerManager::handleRoot() {
    _server->sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    _server->send(200, "text/html", INDEX_HTML);
}

void EmbeddedWebServerManager::handleApiThermal() {
    if (_thermalMgr == nullptr) {
        _server->send(503, "application/json", "{\"error\":\"Thermal manager not ready\"}");
        return;
    }

    ThermalFrame frame;
    _thermalMgr->readFrame(frame);

    // 768 piksel JSON için güvenli tampon boyutu (~8 KB)
    static char jsonBuffer[8192];
    size_t len = _thermalMgr->serializeFrameCompactJson(frame, jsonBuffer, sizeof(jsonBuffer));

    // JSON nesnesi bitişine (}) batarya telemetrisini doğrudan göm (Tek HTTP isteğinde sıfır gecikme)
    if (len > 2 && jsonBuffer[len - 1] == '}') {
        float voltage = 4.18f;
        uint8_t pct = 96;
        bool isCharging = true;
        const char* status = "SARJ OLUYOR (TP4056)";

        if (_hwMgr != nullptr) {
            voltage = _hwMgr->getBatteryVoltage();
            pct = _hwMgr->getBatteryPercentage();
            isCharging = _hwMgr->isBatteryCharging();
            status = _hwMgr->getBatteryStatusString();
        }

        snprintf(jsonBuffer + len - 1, sizeof(jsonBuffer) - len + 1,
            ",\"bat\":{\"v\":%.2f,\"pct\":%u,\"chg\":%s,\"stat\":\"%s\"}}",
            voltage,
            pct,
            isCharging ? "true" : "false",
            status);
    }

    _server->sendHeader("Access-Control-Allow-Origin", "*");
    _server->sendHeader("Cache-Control", "no-store");
    _server->send(200, "application/json", jsonBuffer);
}

void EmbeddedWebServerManager::handleApiBattery() {
#if defined(ARDUINO) && defined(ESP32)
    if (_server != nullptr && _hwMgr != nullptr) {
        if (_server->hasArg("charging")) {
            int ch = _server->arg("charging").toInt();
            _hwMgr->setChargingSimulation(ch == 1);
        } else if (_server->hasArg("toggle")) {
            _hwMgr->setChargingSimulation(!_hwMgr->isBatteryCharging());
        }
    }
#endif

    float voltage = 4.02f;
    uint8_t pct = 75;
    bool isCharging = false;
    const char* status = "PILDE CALISIYOR";

    if (_hwMgr != nullptr) {
        voltage = _hwMgr->getBatteryVoltage();
        pct = _hwMgr->getBatteryPercentage();
        isCharging = _hwMgr->isBatteryCharging();
        status = _hwMgr->getBatteryStatusString();
    }

    char json[256];
    snprintf(json, sizeof(json),
        "{\"voltage\":%.2f,\"percentage\":%u,\"is_charging\":%s,\"status\":\"%s\"}",
        voltage,
        pct,
        isCharging ? "true" : "false",
        status);

    _server->sendHeader("Access-Control-Allow-Origin", "*");
    _server->sendHeader("Cache-Control", "no-store");
    _server->send(200, "application/json", json);
}

void EmbeddedWebServerManager::handleApiTelemetry() {
    float voltage = 4.02f;
    uint8_t pct = 75;
    bool isCharging = false;
    const char* status = "PILDE CALISIYOR";

    if (_hwMgr != nullptr) {
        voltage = _hwMgr->getBatteryVoltage();
        pct = _hwMgr->getBatteryPercentage();
        isCharging = _hwMgr->isBatteryCharging();
        status = _hwMgr->getBatteryStatusString();
    }

    char json[384];
    snprintf(json, sizeof(json),
        "{\"uptime\":%lu,\"heap\":%u,\"cpu\":%u,\"battery\":{\"voltage\":%.2f,\"percentage\":%u,\"is_charging\":%s,\"status\":\"%s\"}}",
        static_cast<unsigned long>(millis() / 1000),
        static_cast<unsigned int>(ESP.getFreeHeap()),
        static_cast<unsigned int>(ESP.getCpuFreqMHz()),
        voltage,
        pct,
        isCharging ? "true" : "false",
        status);

    _server->sendHeader("Access-Control-Allow-Origin", "*");
    _server->send(200, "application/json", json);
}

void EmbeddedWebServerManager::handleNotFound() {
    _server->sendHeader("Location", "/");
    _server->send(302, "text/plain", "");
}
#endif
