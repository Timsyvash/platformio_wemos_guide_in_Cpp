#include "resin.h"

namespace
{
    constexpr unsigned long WIFI_RETRY_INTERVAL_MS = 250;
    constexpr unsigned long MDNS_RETRY_INTERVAL_MS = 500;
}

Resin::Resin() {}
Resin::~Resin() {}

void Resin::Setup(String deviceType, String applicationUUID, String split,
                  String ssid, String password, bool led)
{
    _deviceType = deviceType;
    _applicationUUID = applicationUUID;
    _split = split;
    _ssid = ssid;
    _password = password;
    _led = led;
    _httpStarted = false;
    _wifiConnectedLogged = false;

    if (_led)
    {
        pinMode(LED_BUILTIN, OUTPUT);
        digitalWrite(LED_BUILTIN, HIGH);
    }

    _host = _deviceType + _split + _applicationUUID + _split + String(ESP.getChipId());
    Serial.println(_host);

    WiFi.mode(WIFI_STA);
    WiFi.setAutoConnect(true);
    WiFi.setAutoReconnect(true);
    WiFi.hostname(_host);

    startWifiAttempt(millis());
}

void Resin::startWifiAttempt(unsigned long now)
{
    Serial.print("Connecting");
    WiFi.begin(_ssid.c_str(), _password.c_str());
    _lastWifiRetryMs = now;
    _wifiConnectedLogged = false;
    _state = State::WIFI_CONNECTING;
    _lastWifiBeginMs = now;
}

void Resin::startMdnsIfNeeded(unsigned long now)
{
    if (now - _lastMdnsRetryMs < MDNS_RETRY_INTERVAL_MS)
    {
        return;
    }
    _lastMdnsRetryMs = now;

    if (MDNS.begin(_host.c_str()))
    {
        Serial.println("mDNS responder started");
        startHttpServerOnce();
        MDNS.addService("http", "tcp", 80);
        _state = State::READY;
    }
    else
    {
        Serial.print(".");
    }
}

void Resin::startHttpServerOnce()
{
    if (_httpStarted)
    {
        return;
    }

    _httpServer.on("/", HTTP_GET, [this]()
                   {
        String html = "<!doctype html><html><head><meta charset='utf-8'><title>" + _host + "</title></head>"
                      "<body><h2>" + _host + "</h2>"
                      "<p>IP: " + WiFi.localIP().toString() + "</p>"
                      "<p><a href='/update'>Перейти до OTA-оновлення (/update)</a></p>"
                      "</body></html>";
        _httpServer.send(200, "text/html; charset=utf-8", html); });

    _httpUpdater.setup(&_httpServer);
    _httpServer.begin();
    _httpStarted = true;
}

void Resin::updateLed()
{
    if (!_led)
    {
        return;
    }
    if (WiFi.status() == WL_CONNECTED)
    {
        digitalWrite(LED_BUILTIN, LOW);
    }
    else
    {
        digitalWrite(LED_BUILTIN, HIGH);
    }
}

void Resin::Loop()
{
    unsigned long now = millis();

    if (WiFi.status() != WL_CONNECTED)
    {
        if (_state != State::WIFI_CONNECTING)
        {
            _state = State::WIFI_CONNECTING;
            _wifiConnectedLogged = false;
            _lastWifiBeginMs = now;
        }

        if (now - _lastWifiRetryMs >= WIFI_RETRY_INTERVAL_MS)
        {
            _lastWifiRetryMs = now;
            Serial.print(".");
        }

        if (now - _lastWifiBeginMs >= WIFI_BEGIN_RETRY_MS)
        {
            _lastWifiBeginMs = now;
            Serial.println();
            Serial.print("WiFi status=");
            Serial.print((int)WiFi.status());
            Serial.println(", retrying WiFi.begin...");
            WiFi.disconnect();
            WiFi.begin(_ssid.c_str(), _password.c_str());

            int n = WiFi.scanNetworks();
            Serial.print("Networks found: ");
            Serial.println(n);
            for (int i = 0; i < n; ++i)
            {
                Serial.print(i + 1);
                Serial.print(": ");
                Serial.print(WiFi.SSID(i));
                Serial.print(" (");
                Serial.print(WiFi.RSSI(i));
                Serial.println(" dBm)");
            }
        }

        updateLed();
        return;
    }

    _lastWifiBeginMs = now;

    if (!_wifiConnectedLogged)
    {
        _wifiConnectedLogged = true;
        Serial.println();
        Serial.print("Connected, IP address: ");
        Serial.println(WiFi.localIP());
        _state = State::MDNS_STARTING;
        _lastMdnsRetryMs = now - MDNS_RETRY_INTERVAL_MS;
    }

    if (_state == State::MDNS_STARTING)
    {
        startMdnsIfNeeded(now);
    }

    if (_state == State::READY)
    {
        MDNS.update();
        _httpServer.handleClient();
    }

    updateLed();
}
