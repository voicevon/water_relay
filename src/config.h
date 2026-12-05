#ifndef CONFIG_H
#define CONFIG_H

// ============================================================
//  全局配置文件 — 所有硬件参数、协议常量、网络配置的唯一来源
// ============================================================

// -------- 直接控制 GPIO 引脚配置 --------
// 3路继电器/水泵引脚
#define RELAY_PIN_CH0   18
#define RELAY_PIN_CH1   19
#define RELAY_PIN_CH2   21

// 继电器高低电平控制逻辑反转定义 (LOW为通电开启，HIGH为断电关闭)
#define RELAY_ON        LOW
#define RELAY_OFF       HIGH


// 3路传感器通道状态指示灯引脚
#define LED_PIN_CH0     13
#define LED_PIN_CH1     14
#define LED_PIN_CH2     4

// 10步状态机阶段指示灯引脚 (对应 Stage 0 ~ 9)
#define LED_PIN_STAGE_0  16
#define LED_PIN_STAGE_1  17
#define LED_PIN_STAGE_2  25
#define LED_PIN_STAGE_3  26
#define LED_PIN_STAGE_4  27
#define LED_PIN_STAGE_5  22
#define LED_PIN_STAGE_6  23
#define LED_PIN_STAGE_7  32
#define LED_PIN_STAGE_8  33
#define LED_PIN_STAGE_9  5

// 系统运行状态指示灯 (板载 LED)
#define STATUS_LED_PIN   2

// -------- 传感器通道对齐映射表 --------
// 传感器节点 FengBLE 广播 4 个通道 (Ch0~Ch3)
// 这里映射哪三个传感器通道到我们的 3 路水泵控制 (0~2)
#define SENSOR_MAP_PUMP_0   0   // 物理 Ch0 -> 水泵继电器 0
#define SENSOR_MAP_PUMP_1   1   // 物理 Ch1 -> 水泵继电器 1
#define SENSOR_MAP_PUMP_2   2   // 物理 Ch2 -> 水泵继电器 2

// -------- 10阶段采样与抽空时间常量配置 --------
#define STABILIZATION_TIME_SEC   180    // 稳定触发等待时间（秒，默认3分钟，对应 Stage 2）
#define WATER_LOST_DEBOUNCE_SEC  15     // 采样中途失水防抖时长（秒，Stage 3~7 连续失水达此时长触发排空）
#define SIGNAL_LOST_TIME_SEC     180    // 信号丢失等待触发抽空时间（秒，默认3分钟，对应 Stage 8 连续失水）
#define FINISHED_AUTO_RESET_SEC  600    // 结束后自动复位超时时间（秒，默认10分钟，对应 Stage 10）
#define DEFAULT_PUMP_WORK_SEC    10     // 默认单次泵工作时长（秒）
#define DEFAULT_SAFETY_FACTOR    0.75f  // 默认采样安全系数
#define MANUAL_PUMP_TEST_SEC     15     // 手动测试水泵单次运行时长（秒）
#define MANUAL_PUMP_TEST_MS      (MANUAL_PUMP_TEST_SEC * 1000UL)

// 默认各通道预期总时长（秒）：通道0(1.5h), 通道1(2.0h), 通道2(40m)
#define DEFAULT_EXPECTED_DUR_CH0 5400
#define DEFAULT_EXPECTED_DUR_CH1 7200
#define DEFAULT_EXPECTED_DUR_CH2 2400

// -------- BLE 扫描参数 --------
#define TARGET_BLE_NAME      "FengBLE"
#define BLE_COMPANY_ID_VAL   0xFFFF
#define BLE_SCAN_DURATION_S  5      // 单次扫描时长（秒）

// -------- WiFi 网络配置 --------
#define FACTORY_WIFI_SSID       "Juanjifen"
#define FACTORY_WIFI_PASSWORD   "12344321"

#define FACTORY_WIFI_AP_SSID    "AP_Relay"
#define FACTORY_WIFI_AP_PASSWORD "12344321"

// -------- MQTT Broker 配置 --------
#define FACTORY_MQTT_BROKER     "voicevon.vicp.io"
#define FACTORY_MQTT_PORT       1883
#define FACTORY_MQTT_USERNAME   "von"
#define FACTORY_MQTT_PASSWORD   "" // 视环境决定

// 站点名称定义（作为过滤依据）
#define FACTORY_DEVICE_NAME         "home"

// MQTT 非阻塞重连最小间隔（毫秒）
#define MQTT_RECONNECT_INTERVAL_MS  5000UL

// 系统状态 MQTT 动态心跳间隔（毫秒）：任意通道活跃 10s，全空闲 30s
#define STATUS_PUBLISH_ACTIVE_MS    10000UL
#define STATUS_PUBLISH_IDLE_MS      30000UL

// 多通道并发时，板载 10 步阶段指示灯轮流切换周期（毫秒）
#define STAGE_LED_ROTATE_MS         3000UL

#endif // CONFIG_H
