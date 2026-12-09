#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>

class Resin
{
public:
    Resin();
    ~Resin();

    void Setup(String deviceType, String applicationUUID, String split,
               String ssid, String password, bool led = true);
    void Loop();

private:
    enum class State
    {
        WIFI_CONNECTING,
        MDNS_STARTING,
        READY
    };

    void startWifiAttempt(unsigned long now);
    void startMdnsIfNeeded(unsigned long now);
    void startHttpServerOnce();
    void updateLed();

    String _deviceType;
    String _applicationUUID;
    String _split;
    String _ssid;
    String _password;
    String _host;
    bool _led = true;

    State _state = State::WIFI_CONNECTING;
    bool _httpStarted = false;
    bool _wifiConnectedLogged = false;

    unsigned long _lastWifiRetryMs = 0;
    unsigned long _lastMdnsRetryMs = 0;

    unsigned long _lastWifiBeginMs = 0;
    static constexpr unsigned long WIFI_BEGIN_RETRY_MS = 15000;

    ESP8266WebServer _httpServer{80};
    ESP8266HTTPUpdateServer _httpUpdater;
};
