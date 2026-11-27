#!/usr/bin/env python3
"""
ESP32 Canlı Termal Isı Haritası Web Sunucusu
Bilgisayar ve mobil cihazların aynı yerel ağdan bağlanabilmesi için hafif HTTP sunucusu.
Kullanım: python3 web/server.py [port]
"""

import http.server
import socketserver
import socket
import os
import sys

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
WEB_DIR = os.path.dirname(os.path.abspath(__file__))

def get_local_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        # Harici bir hedefe bağlanma denemesiyle yerel IP tespiti
        s.connect(('8.8.8.8', 80))
        ip = s.getsockname()[0]
    except Exception:
        ip = '127.0.0.1'
    finally:
        s.close()
    return ip

class CustomHandler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=WEB_DIR, **kwargs)

    def end_headers(self):
        # CORS ve önbellek engelleme başlıkları
        self.send_header('Access-Control-Allow-Origin', '*')
        self.send_header('Cache-Control', 'no-store, no-cache, must-revalidate')
        super().end_headers()

def main():
    local_ip = get_local_ip()
    print("=" * 65)
    print("       ESP32 TERMAL ISI HARİTASI & TELEMETRİ WEB SUNUCUSU        ")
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
