#include "web_config.h"
#include "nvs_config.h"
#include "data_cache.h"
#include "index_html.h"
#include "config.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebServer.h>

// ============================================================
//  Web 服务器实例（服务层私有）
// ============================================================
static WebServer s_server(80);

// ============================================================
//  辅助函数：打印当前 WiFi 模式状态
// ============================================================
static void print_wifi_status(const char* label) {
    wifi_mode_t mode = WiFi.getMode();
    const char* mode_str = "UNKNOWN";
    if (mode == WIFI_OFF)         mode_str = "OFF";
    else if (mode == WIFI_STA)    mode_str = "STA";
    else if (mode == WIFI_AP)     mode_str = "AP";
    else if (mode == WIFI_AP_STA) mode_str = "AP_STA";

    Serial.printf("[%s] Current WiFi Mode: %s, AP IP: %s, Station IP: %s, Station Status: %d\n",
                  label, mode_str,
                  WiFi.softAPIP().toString().c_str(),
                  WiFi.localIP().toString().c_str(),
                  WiFi.status());
}

// ============================================================
//  REST API 处理函数
// ============================================================

#include <SmartGateway.h>
#include "SamplingController.h"

extern SmartGateway gateway;
extern SamplingController sensors[3];

// GET /api/data — 返回实时网关状态及传感器/继电器数据
static void handle_get_data() {
    StaticJsonDocument<1536> doc;
    bool wifiOk = (WiFi.status() == WL_CONNECTED);

    doc["station"]        = get_station_name();
    doc["ssid"]           = wifiOk ? WiFi.SSID() : "";
    doc["ip"]             = wifiOk ? WiFi.localIP().toString() : "";
    doc["rssi"]           = wifiOk ? WiFi.RSSI() : 0;
    doc["wifi_connected"] = wifiOk;
    doc["mqtt_connected"] = (gateway.getNetworkState() == STATE_MQTT_CONNECTED);
    doc["bus_v5"]         = roundf(data_cache_get_bus_v5() * 100.0f) / 100.0f;
    doc["bus_v5_ok"]      = data_cache_get_bus_v5_ok();

    JsonArray sensorsArr = doc.createNestedArray("sensors");
    for (int i = 0; i < 3; i++) {
        const SensorCache& s = data_cache_get_sensor(i);
        JsonObject obj = sensorsArr.createNestedObject();
        if (isnan(s.temp_c) || isinf(s.temp_c)) obj["temp_c"] = nullptr;
        else obj["temp_c"] = roundf(s.temp_c * 100.0f) / 100.0f;
        if (isnan(s.cool_ratio) || isinf(s.cool_ratio)) obj["cool_ratio"] = nullptr;
        else obj["cool_ratio"] = roundf(s.cool_ratio * 1000.0f) / 1000.0f;
        obj["state"]      = s.state;
        obj["heating"]    = s.heating;
        obj["probe_type"] = s.probe_type;
        obj["detected"]   = s.detected;
    }

    JsonArray relaysArr = doc.createNestedArray("relays");
    for (int i = 0; i < 3; i++) {
        const RelayCache& r = data_cache_get_relay(i);
        JsonObject obj = relaysArr.createNestedObject();
        obj["id"]       = i + 1;
        obj["active"]   = r.active;
        obj["stage"]    = r.stage;
        obj["pump_on"]  = r.pump_on;
        obj["on_count"] = r.on_count;
        obj["detected"] = r.detected;
    }

    String json;
    serializeJson(doc, json);
    s_server.send(200, "application/json", json);
}

// GET /api/sysconfig — 返回系统与网络配置
static void handle_get_sysconfig() {
    StaticJsonDocument<512> doc;
    doc["ssid"]      = get_sta_ssid();
    doc["pass"]      = get_sta_password();
    doc["name"]      = get_station_name();
    doc["broker"]    = get_mqtt_broker();
    doc["port"]      = get_mqtt_port();
    doc["user"]      = get_mqtt_user();
    doc["pass_mqtt"] = get_mqtt_pass();

    String json;
    serializeJson(doc, json);
    s_server.send(200, "application/json", json);
}

// POST /api/sysconfig — 保存系统配置到 NVS
static void handle_post_sysconfig() {
    bool wifiChanged = false;
    bool mqttChanged = false;

    if (s_server.hasArg("ssid"))      wifiChanged |= nvs_set_sta_ssid(s_server.arg("ssid"));
    if (s_server.hasArg("password"))  wifiChanged |= nvs_set_sta_password(s_server.arg("password"));
    if (s_server.hasArg("name"))      mqttChanged |= nvs_set_station_name(s_server.arg("name"));
    if (s_server.hasArg("broker"))    mqttChanged |= nvs_set_mqtt_broker(s_server.arg("broker"));
    if (s_server.hasArg("port"))      mqttChanged |= nvs_set_mqtt_port(s_server.arg("port").toInt());
    if (s_server.hasArg("user"))      mqttChanged |= nvs_set_mqtt_user(s_server.arg("user"));
    if (s_server.hasArg("pass_mqtt")) mqttChanged |= nvs_set_mqtt_pass(s_server.arg("pass_mqtt"));

    if (wifiChanged) {
        Serial.println("[WebConfig] WiFi credentials updated to NVS.");
        gateway.updateWifiCredentials(get_sta_ssid(), get_sta_password());
    }
    if (mqttChanged) {
        Serial.println("[WebConfig] MQTT & station config updated to NVS.");
        gateway.updateMqttConfig(get_mqtt_broker(), (uint16_t)get_mqtt_port(),
                                 get_mqtt_user(), get_mqtt_pass(), get_station_name());
    }
    s_server.send(200, "text/plain", "OK");
}

// GET /api/scan — 扫描附近 WiFi 并按信号强度排序返回
static void handle_wifi_scan() {
    constexpr int MAX_SCAN_SORT = 64;
    int n = WiFi.scanNetworks(false, false);
    StaticJsonDocument<1536> doc;
    JsonArray nets = doc.createNestedArray("networks");
    if (n > 0) {
        int total = n < MAX_SCAN_SORT ? n : MAX_SCAN_SORT;
        int indices[MAX_SCAN_SORT];
        for (int i = 0; i < total; i++) indices[i] = i;
        for (int i = 0; i < total - 1; i++) {
            for (int j = i + 1; j < total; j++) {
                if (WiFi.RSSI(indices[j]) > WiFi.RSSI(indices[i])) {
                    int temp = indices[i];
                    indices[i] = indices[j];
                    indices[j] = temp;
                }
            }
        }
        int count = total < 15 ? total : 15;
        for (int i = 0; i < count; i++) {
            int idx = indices[i];
            JsonObject obj = nets.createNestedObject();
            obj["ssid"] = WiFi.SSID(idx);
            obj["rssi"] = WiFi.RSSI(idx);
        }
    }
    WiFi.scanDelete();
    String json;
    serializeJson(doc, json);
    s_server.send(200, "application/json", json);
}

// GET /api/paramconfig — 返回各个通道的预计流量时间(分钟)与水泵动作时长(秒)
static void handle_get_paramconfig() {
    StaticJsonDocument<256> doc;
    doc["dur_0"]  = get_expected_dur(0) / 60.0f;
    doc["pump_0"] = get_pump_work_sec(0);
    doc["dur_1"]  = get_expected_dur(1) / 60.0f;
    doc["pump_1"] = get_pump_work_sec(1);
    doc["dur_2"]  = get_expected_dur(2) / 60.0f;
    doc["pump_2"] = get_pump_work_sec(2);

    String json;
    serializeJson(doc, json);
    s_server.send(200, "application/json", json);
}

// POST /api/paramconfig — 保存运行参数至 NVS 并更新状态机
static void handle_post_paramconfig() {
    bool changed = false;
    for (int i = 0; i < 3; i++) {
        String durArg = "dur_" + String(i);
        String pumpArg = "pump_" + String(i);
        if (s_server.hasArg(durArg)) {
            float durMinutes = s_server.arg(durArg).toFloat();
            uint32_t newDurSec = (uint32_t)(durMinutes * 60.0f);
            if (nvs_set_expected_dur(i, newDurSec)) {
                sensors[i].updateParameters(newDurSec, sensors[i].pumpWorkTime);
                changed = true;
            }
        }
        if (s_server.hasArg(pumpArg)) {
            uint32_t newPumpSec = (uint32_t)s_server.arg(pumpArg).toInt();
            if (nvs_set_pump_work_sec(i, newPumpSec)) {
                sensors[i].updateParameters(sensors[i].expectedDuration, newPumpSec);
                changed = true;
            }
        }
    }
    if (changed) {
        Serial.println("[WebConfig] Sensor parameters updated via Web Config and saved to NVS.");
    }
    s_server.send(200, "text/plain", "OK");
}

// ============================================================
//  公共接口实现
// ============================================================

void web_config_init() {
    // 1. 初始化 NVS 配置层
    nvs_config_init();

    // 2. 启动 WiFi AP_STA 混合模式
    print_wifi_status("WebConfig BEFORE softAP");
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(FACTORY_WIFI_AP_SSID, FACTORY_WIFI_AP_PASSWORD);
    print_wifi_status("WebConfig AFTER softAP");

    // 3. 挂载路由
    s_server.on("/", HTTP_GET, []() {
        s_server.send_P(200, "text/html", INDEX_HTML);
    });
    s_server.on("/api/data",        HTTP_GET,  handle_get_data);
    s_server.on("/api/sysconfig",   HTTP_GET,  handle_get_sysconfig);
    s_server.on("/api/sysconfig",   HTTP_POST, handle_post_sysconfig);
    s_server.on("/api/scan",        HTTP_GET,  handle_wifi_scan);
    s_server.on("/api/paramconfig", HTTP_GET,  handle_get_paramconfig);
    s_server.on("/api/paramconfig", HTTP_POST, handle_post_paramconfig);

    s_server.begin();
    Serial.println("[WebConfig] Built-in Web Server started on port 80");
}

void web_config_loop() {
    // 防回退机制：检测 WiFi 模式是否被外部库强制切回 STA
    if (WiFi.getMode() == WIFI_STA) {
        Serial.println("[WebConfig] WiFi mode was reverted to STA. Restoring AP_STA and restarting softAP...");
        WiFi.mode(WIFI_AP_STA);
        WiFi.softAP(FACTORY_WIFI_AP_SSID, FACTORY_WIFI_AP_PASSWORD);
        print_wifi_status("WebConfig RESTORED AP_STA");
    }
    s_server.handleClient();
}

// ============================================================
//  web_config.h 中声明的缓存更新接口（转发至 data_cache）
// ============================================================
void web_config_update_sensor(int idx, float temp_c, float cool_ratio,
                              uint8_t state, bool heating, uint8_t probe_type, bool detected) {
    data_cache_update_sensor(idx, temp_c, cool_ratio, state, heating, probe_type, detected);
}

void web_config_update_bus_v5(float bus_v5, bool bus_v5_ok) {
    data_cache_update_bus_v5(bus_v5, bus_v5_ok);
}

void web_config_update_relay(int idx, bool active, int stage,
                              bool pump_on, int on_count, bool detected) {
    data_cache_update_relay(idx, active, stage, pump_on, on_count, detected);
}
