#!/usr/bin/env python3
"""
ESP32 Canlı Termal Isı Haritası Web Sunucusu (Sadece Gerçek Sensör Verisi)
Bilgisayar ve mobil cihazların aynı yerel ağdan bağlanabilmesi için HTTP sunucusu
ve ESP32-C6 USB Seri Port (/api/thermal) köprüsü.
Kullanım: python3 web/server.py [port]
"""

import glob
import http.server
import json
import os
import re
import socket
import socketserver
import sys
import threading
import time

try:
    import serial
except ImportError:
    serial = None

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
WEB_DIR = os.path.dirname(os.path.abspath(__file__))
ROWS = 24
COLS = 32

LINE_RE = re.compile(
    r"Amb=([-+]?\d+(?:\.\d+)?)\s*C\s*\|\s*Obj=([-+]?\d+(?:\.\d+)?)\s*C\s*\|\s*Kaynak=([^\s|]+)"
)

state_lock = threading.Lock()
latest_real_state = {
    "connected": False,
    "port": None,
    "ambient": None,
    "object": None,
    "source": None,
    "updated_at": 0.0,
}


def find_serial_port():
    env_port = os.environ.get("ESP32_SERIAL_PORT")
    if env_port and os.path.exists(env_port):
        return env_port
    candidates = sorted(glob.glob("/dev/cu.usbmodem*") + glob.glob("/dev/cu.usbserial*"))
    return candidates[0] if candidates else None


def serial_reader_loop():
    if serial is None:
        print("[WARN] pyserial kurulu degil; USB seri koprusu devre disi.")
        return

    while True:
        port = find_serial_port()
        if not port:
            with state_lock:
                latest_real_state["connected"] = False
                latest_real_state["port"] = None
            time.sleep(1.5)
            continue

        try:
            ser = serial.Serial()
            ser.port = port
            ser.baudrate = 115200
            ser.timeout = 1.0
            ser.dtr = False
            ser.rts = False
            ser.open()
            print(f"[OK] ESP32 seri portu baglandi: {port}")

            while True:
                raw = ser.readline()
                if not raw:
                    continue
                line = raw.decode("utf-8", errors="replace").strip()
                m = LINE_RE.search(line)
                if not m:
                    continue

                amb = float(m.group(1))
                obj = float(m.group(2))
                src = m.group(3)

                # Yalnizca gercek donanim verisini kabul et (MOCK satirlari yoksay)
                if "MOCK" in src.upper():
                    continue

                with state_lock:
                    latest_real_state["connected"] = True
                    latest_real_state["port"] = port
                    latest_real_state["ambient"] = amb
                    latest_real_state["object"] = obj
                    latest_real_state["source"] = src
                    latest_real_state["updated_at"] = time.time()
        except Exception as exc:
            print(f"[WARN] Seri port baglantisi koptu ({port}): {exc}")
            with state_lock:
                latest_real_state["connected"] = False
            time.sleep(1.5)


def get_local_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("8.8.8.8", 80))
        ip = s.getsockname()[0]
    except Exception:
        ip = "127.0.0.1"
    finally:
        s.close()
    return ip


class CustomHandler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=WEB_DIR, **kwargs)

    def end_headers(self):
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Cache-Control", "no-store, no-cache, must-revalidate")
        super().end_headers()

    def do_GET(self):
        if self.path.startswith("/api/thermal"):
            self.handle_api_thermal()
            return
        if self.path.startswith("/api/battery"):
            self.send_json(200, {"connected": False})
            return
        super().do_GET()

    def send_json(self, code, payload):
        body = json.dumps(payload).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def handle_api_thermal(self):
        with state_lock:
            snap = dict(latest_real_state)

        fresh = snap["connected"] and (time.time() - snap["updated_at"] < 5.0)
        if not fresh or snap["object"] is None:
            self.send_json(503, {"connected": False, "error": "Gercek sensor verisi bekleniyor"})
            return

        obj = snap["object"]
        amb = snap["ambient"]
        # Gercek tek noktali MLX90614 olcumunu tum 24x32 alana sabit gercek deger olarak yansit
        data = [round(obj, 2)] * (ROWS * COLS)
        self.send_json(
            200,
            {
                "connected": True,
                "source": snap["source"],
                "ambient": round(amb, 2),
                "object": round(obj, 2),
                "min": round(obj, 2),
                "max": round(obj, 2),
                "mean": round(obj, 2),
                "hx": COLS // 2,
                "hy": ROWS // 2,
                "cx": COLS // 2,
                "cy": ROWS // 2,
                "data": data,
            },
        )


def main():
    t = threading.Thread(target=serial_reader_loop, daemon=True)
    t.start()

    local_ip = get_local_ip()
    print("=" * 65)
    print("  ESP32 TERMAL ISI HARİTASI WEB SUNUCUSU (GERÇEK SENSÖR MODU)   ")
    print("=" * 65)
    print(f"[*] Dizin         : {WEB_DIR}")
    print(f"[*] Bilgisayardan : http://localhost:{PORT}")
    print(f"[*] Mobilden      : http://{local_ip}:{PORT}")
    print("=" * 65)
    print("Durdurmak için Ctrl+C tuşlarına basınız.\n")

    socketserver.TCPServer.allow_reuse_address = True
    with socketserver.TCPServer(("", PORT), CustomHandler) as httpd:
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            print("\nSunucu kapatıldı.")


if __name__ == "__main__":
    main()
