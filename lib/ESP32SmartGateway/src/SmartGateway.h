#ifndef SMART_GATEWAY_H
#define SMART_GATEWAY_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <atomic>

// 网络状态枚举（保持与主程序及 Web 端完全兼容）
enum NetworkState {
    STATE_DISCONNECTED,      // 完全断开
    STATE_WIFI_CONNECTING,   // WiFi 正在尝试连接
    STATE_WIFI_CONNECTED,    // WiFi 已连接成功，MQTT 未连接
    STATE_MQTT_CONNECTING,   // WiFi 已连接，MQTT 正在尝试连接
    STATE_MQTT_CONNECTED     // WiFi 与 MQTT 均已成功连接
};

// 传感器数据源类型
enum class SensorSource {
    BLE,
    MQTT
};

// 智能网关配置结构体
struct SmartGatewayConfig {
    // WiFi 与 MQTT 连接配置
    String wifiSsid;
    String wifiPassword;
    String mqttBroker;
    uint16_t mqttPort = 1883;
    String mqttUsername;
    String mqttPassword;
    String stationName; // 站点名称，用于动态主题拼接

    // BLE 扫描参数
    String targetBleName = "FengBLE";
    uint16_t bleCompanyIdVal = 0xFFFF;
    uint32_t bleScanDurationS = 5;

    // MQTT 协议参数
    String mqttSensorDataSub = "water/sensor/status";
    uint32_t mqttReconnectIntervalMs = 5000;
};

// 热脉冲传感器 3 通道解包结构 (Thermal Pulse v2)
struct ThermalSensorPacket {
    float   tempC[3];        // 实时温度 (℃, NAN = 离线)
    float   coolRatio[3];    // 冷却衰减比 (0.0~1.0, NAN = 未出结果)
    uint8_t state[3];        // 0=EMPTY, 1=LIQUID, 2=WAIT, 3=FAULT
    bool    heating[3];      // 是否正在加热
    uint8_t probeType[3];    // 0=STEEL, 1=CERAMIC
    uint8_t activeCh;        // 当前轮巡通道 0..2
    float   busV5;           // 5V 加热母线电压
    bool    busV5Ok;         // 5V 母线正常
    bool    calibrating;     // 是否正在空管调参
};

class SmartGateway {
public:
    // 事件回调函数指针定义 (Thermal Pulse v2)
    typedef void (*SensorDataCallback)(const ThermalSensorPacket& pkt);
    typedef void (*BleTimeoutCallback)();
    typedef void (*ConfigDurationCallback)(int sensorId, float durationMinutes);
    typedef void (*ConfigPumpTimeCallback)(int sensorId, float pumpTimeSeconds);

    SmartGateway(SensorSource source = SensorSource::BLE);
    ~SmartGateway();

    // 初始化网关（WiFi, MQTT, BLE）
    void begin(const SmartGatewayConfig& config);

    // 立即更新 WiFi 凭据并重连（Web 配置保存后调用，无需重启）
    void updateWifiCredentials(const String& ssid, const String& pass);

    // 立即更新 MQTT 与站点配置并断开旧连接触发热重连（无需重启）
    void updateMqttConfig(const String& broker, uint16_t port,
                          const String& user, const String& pass,
                          const String& stationName);
    
    // 心跳维护函数，需在主循环中非阻塞调用
    void loop();

    // 注册事件回调
    void onSensorData(SensorDataCallback cb);
    void onBleTimeout(BleTimeoutCallback cb);
    void onConfigDuration(ConfigDurationCallback cb);
    void onConfigPumpTime(ConfigPumpTimeCallback cb);

    // 上报数据与状态接口
    bool publishStatus(const char* jsonPayload);
    bool publishSensorState(int sensorId, int stage, const char* remark, float duration, int pumpTime, uint32_t uptime, uint32_t stageStartSec);
    bool publishPhotoTake(const char* targetStation);

    // 获取当前站点名称
    const char* getStationName() const { return _stationName.c_str(); }
    
    // 查询蓝牙连接状态
    bool isBleConnected() const;

    // 查询网络状态
    NetworkState getNetworkState();

    // 更新扫描状态
    void setScanning(bool val) { _isScanning.store(val); }

private:
    static SmartGateway* _instance;
    SensorSource _sensorSource;
    
    SensorDataCallback _sensorCb = nullptr;
    BleTimeoutCallback _bleTimeoutCb = nullptr;
    ConfigDurationCallback _durationCb = nullptr;
    ConfigPumpTimeCallback _pumpTimeCb = nullptr;

    WiFiClient _espClient;
    PubSubClient _mqttClient;
    SemaphoreHandle_t _mqttMutex = NULL;

    BLEScan* _pBLEScan = nullptr;

    String _wifiSsid;
    String _wifiPassword;
    String _mqttBroker;
    uint16_t _mqttPort = 1883;
    String _mqttUsername;
    String _mqttPassword;

    String _stationName;
    String _mqttSensorDataSub;
    String _targetBleName;
    uint16_t _bleCompanyIdVal = 0xFFFF;
    uint32_t _bleScanDurationS = 5;
    uint32_t _mqttReconnectIntervalMs = 5000;

    IPAddress _resolvedBrokerIp;
    std::atomic<bool> _mqttConnecting{false};
    unsigned long _lastDnsResolveMs = 0;
    unsigned long _lastMqttReconnectAttempt = 0;
    unsigned long _lastWifiReconnectAttempt = 0;

    int _lastSeqNum = -1;
    std::atomic<bool> _bleConnected{false};
    std::atomic<bool> _isScanning{false};
    std::atomic<uint32_t> _lastBlePacketTime{0};
    std::atomic<bool> _pendingRestart{false};

    void setupBLE();
    IPAddress resolveBrokerIp();
    
    static void mqttCallback(char* topic, byte* payload, unsigned int length);
    static void scanCompleteCB(BLEScanResults results);
    void handleMqttMessage(char* topic, byte* payload, unsigned int length);

    class AdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
        void onResult(BLEAdvertisedDevice advertisedDevice) override;
    };

    friend void smartGatewayMqttTask(void* pvParameters);
};

#endif // SMART_GATEWAY_H
