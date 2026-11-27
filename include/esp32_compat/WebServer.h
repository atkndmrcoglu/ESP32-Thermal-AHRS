#ifndef ESP32_COMPAT_WEBSERVER_H
#define ESP32_COMPAT_WEBSERVER_H

#include "Arduino.h"
#include <functional>

enum HTTPMethod {
    HTTP_ANY = 0,
    HTTP_GET = 1,
    HTTP_POST = 2
};

class WebServer {
public:
    explicit WebServer(int port = 80) { (void)port; }
    void begin() {}
    void handleClient() {}
    void on(const char* uri, HTTPMethod method, std::function<void()> handler) {
        (void)uri; (void)method; (void)handler;
    }
    void onNotFound(std::function<void()> handler) { (void)handler; }
    void sendHeader(const char* name, const char* value, bool first = false) {
        (void)name; (void)value; (void)first;
    }
    void send(int code, const char* contentType = nullptr, const char* content = nullptr) {
        (void)code; (void)contentType; (void)content;
    }
};

#endif // ESP32_COMPAT_WEBSERVER_H
