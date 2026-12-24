#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WebSocketsClient.h>
#include <WiFi.h>

#include "intercom_controller.h"

namespace {

constexpr uint8_t kPinRingSenseN = 2;
constexpr uint8_t kPinOpenDrv = 4;
constexpr uint8_t kPinMuteDrv = 5;
constexpr uint8_t kPinStatusLed = 7;
constexpr uint8_t kPinBootBtn = 9;

Preferences prefs;
WebServer server(80);
WebSocketsClient wsClient;
vocat::IntercomController controller("analog_4n");

String deviceId;
String wifiSsid;
String wifiPass;
String cloudHost;
uint16_t cloudPort = 443;
String cloudToken;
bool cloudEnabled = false;
uint32_t lastPushMs = 0;

String buildStateJson() {
    const auto& st = controller.state();
    JsonDocument doc;
    doc["device_id"] = deviceId;
    doc["driver"] = st.driver;
    doc["ringing"] = st.ringing;
    doc["door_opening"] = st.door_opening;
    doc["mute_ringer"] = st.mute_ringer;
    doc["rto_enabled"] = st.rto_enabled;
    doc["rto_single_use"] = st.rto_single_use;
    doc["rto_remaining_s"] = st.rto_remaining_s;
    doc["pulse_ms"] = st.pulse_ms;
    doc["rto_delay_ms"] = st.rto_delay_ms;
    doc["ring_count"] = st.ring_count;
    doc["open_count"] = st.open_count;
    doc["uptime_s"] = millis() / 1000U;
    String out;
    serializeJson(doc, out);
    return out;
}

void applyCommandJson(const String& body) {
    JsonDocument doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) {
        return;
    }
    const uint32_t now = millis();
    if (doc["driver"].is<const char*>()) {
        String drv = doc["driver"].as<String>();
        if (controller.set_profile(drv.c_str())) {
            prefs.putString("driver", drv);
        }
    }
    if (doc["pulse_ms"].is<uint32_t>()) {
        controller.set_pulse_ms(doc["pulse_ms"].as<uint32_t>());
        prefs.putUInt("pulse_ms", controller.state().pulse_ms);
    }
    if (doc["rto_delay_ms"].is<uint32_t>()) {
        controller.set_rto_delay_ms(doc["rto_delay_ms"].as<uint32_t>());
        prefs.putUInt("rto_delay_ms", controller.state().rto_delay_ms);
    }
    if (doc["mute_ringer"].is<bool>()) {
        controller.set_mute(doc["mute_ringer"].as<bool>());
    }
    if (doc["rto_enabled"].is<bool>()) {
        if (doc["rto_enabled"].as<bool>()) {
            uint32_t win = doc["rto_window_s"] | 900U;
            bool single = doc["rto_single_use"] | true;
            controller.arm_rto(win, single, now);
        } else {
            controller.disarm_rto();
        }
    }
    if (doc["open"].is<bool>() && doc["open"].as<bool>()) {
        uint32_t overridePulse = doc["pulse_ms"] | 0U;
        controller.trigger_open(now, overridePulse);
    }
    if (doc["simulate_ring"].is<bool>() && doc["simulate_ring"].as<bool>()) {
        controller.simulate_ring(now);
    }
}

void pushCloudState() {
    if (!cloudEnabled || !wsClient.isConnected()) {
        return;
    }
    String payload = "{\"type\":\"state\",\"data\":" + buildStateJson() + "}";
    wsClient.sendTXT(payload);
}

void setupHttpApi() {
    server.on("/api/v1/state", HTTP_GET, []() {
        server.send(200, "application/json", buildStateJson());
    });
    server.on("/api/v1/command", HTTP_POST, []() {
        applyCommandJson(server.arg("plain"));
        pushCloudState();
        server.send(200, "application/json", buildStateJson());
    });
    server.on("/", HTTP_GET, []() {
        String html = "<!doctype html><meta charset=utf-8><title>Vocat</title>"
                      "<h1>Limen Vocat (" + deviceId + ")</h1>"
                      "<p>Local API active at <code>/api/v1/state</code>.</p>";
        server.send(200, "text/html", html);
    });
    server.begin();
}

void onWsEvent(WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_CONNECTED) {
        pushCloudState();
    } else if (type == WStype_TEXT) {
        String msg(reinterpret_cast<const char*>(payload), length);
        applyCommandJson(msg);
        pushCloudState();
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    // Wi-Fi only (no BLE): explicitly keep Bluetooth disabled
    btStop();

    pinMode(kPinRingSenseN, INPUT_PULLUP);
    pinMode(kPinOpenDrv, OUTPUT);
    pinMode(kPinMuteDrv, OUTPUT);
    pinMode(kPinStatusLed, OUTPUT);
    pinMode(kPinBootBtn, INPUT_PULLUP);
    digitalWrite(kPinOpenDrv, LOW);
    digitalWrite(kPinMuteDrv, LOW);

    prefs.begin("vocat", false);
    uint64_t mac = ESP.getEfuseMac();
    char idBuf[24];
    snprintf(idBuf, sizeof(idBuf), "vocat-%04x", static_cast<uint16_t>(mac & 0xFFFF));
    deviceId = prefs.getString("device_id", idBuf);

    String savedDriver = prefs.getString("driver", "analog_4n");
    controller.set_profile(savedDriver.c_str());
    controller.set_pulse_ms(prefs.getUInt("pulse_ms", 800));
    controller.set_rto_delay_ms(prefs.getUInt("rto_delay_ms", 1000));

    wifiSsid = prefs.getString("wifi_ssid", "");
    wifiPass = prefs.getString("wifi_pass", "");
    cloudHost = prefs.getString("cloud_host", "");
    cloudPort = prefs.getUShort("cloud_port", 443);
    cloudToken = prefs.getString("cloud_token", "");

    if (wifiSsid.length() > 0) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
            delay(100);
        }
    }

    if (WiFi.status() == WL_CONNECTED) {
        if (MDNS.begin(deviceId.c_str())) {
            MDNS.addService("vocat", "tcp", 80);
            MDNS.addServiceTxt("vocat", "tcp", "id", deviceId);
            MDNS.addServiceTxt("vocat", "tcp", "driver", controller.state().driver.c_str());
        }
        if (cloudHost.length() > 0) {
            cloudEnabled = true;
            String path = "/ws/device?id=" + deviceId + "&token=" + cloudToken;
            wsClient.beginSSL(cloudHost.c_str(), cloudPort, path.c_str());
            wsClient.onEvent(onWsEvent);
            wsClient.setReconnectInterval(5000);
        }
    } else {
        // Fallback onboarding SoftAP with per-device passphrase
        WiFi.mode(WIFI_AP);
        String apPass = prefs.getString("ap_pass", "vocat-setup-2026");
        WiFi.softAP(deviceId.c_str(), apPass.c_str());
    }

    setupHttpApi();
}

void loop() {
    const uint32_t now = millis();
    const bool rawRing = (digitalRead(kPinRingSenseN) == LOW);
    const bool newRing = controller.tick(now, rawRing);

    const auto out = controller.outputs();
    digitalWrite(kPinOpenDrv, out.open_drv ? HIGH : LOW);
    digitalWrite(kPinMuteDrv, out.mute_drv ? HIGH : LOW);
    digitalWrite(kPinStatusLed, (controller.state().ringing || out.open_drv) ? HIGH : LOW);

    server.handleClient();
    if (cloudEnabled) {
        wsClient.loop();
        if (newRing || (now - lastPushMs >= 15000U)) {
            pushCloudState();
            lastPushMs = now;
        }
    }
    delay(2);
}
