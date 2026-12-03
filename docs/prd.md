# ESP32 水采样控制与智能网关节点 (`water_relay`) 产品需求与协议文档 (PRD)

> 本文档以 `src/config.h`、`src/SamplingController.cpp`、`src/web_config.cpp` 及 `lib/ESP32SmartGateway` 为唯一真理源（SSOT）。

---

## 1. 项目概述

`water_relay` 是基于 **ESP32 (`esp32dev`, `huge_app.csv`)** 的水采样主控与网关节点：
1. 通过纯被动 BLE 扫描接收热脉冲液位传感器（`water_sensor_thermal`，广播名称 `FengBLE`）发送的 **Thermal Pulse v2** 16 字节主广播单包。
2. 对 3 路通道分别运行独立的 **10 步采样与排空状态机（Stage 1 ~ 10）**，通过 ESP32 原生 GPIO 直接控制 **3 路水泵继电器**、**3 路通道有水指示灯**、**10 路状态机阶段指示灯** 及 **1 路板载网络状态 LED**。
3. 通过内置 `ESP32SmartGateway` 库维护 `WIFI_AP_STA` 双模网络与异步 MQTT 通信，支持状态上报、相机拍照联动、远程参数下发与远程重启。
4. 内置端口 80 Web 服务器与 NVS 持久化配置层，支持局域网或直连热点 `AP_Relay` 完成实时监控与参数热更新。

---

## 2. 硬件架构与原生 GPIO 引脚分配

所有引脚均定义于 `src/config.h`：

| 功能定义 | 宏定义 | GPIO | 驱动电平 / 说明 |
| :--- | :--- | :---: | :--- |
| **水泵继电器 0 (通道 1)** | `RELAY_PIN_CH0` | **18** | 低电平有效 (`RELAY_ON = LOW`, `RELAY_OFF = HIGH`) |
| **水泵继电器 1 (通道 2)** | `RELAY_PIN_CH1` | **19** | 低电平有效 (`RELAY_ON = LOW`, `RELAY_OFF = HIGH`) |
| **水泵继电器 2 (通道 3)** | `RELAY_PIN_CH2` | **21** | 低电平有效 (`RELAY_ON = LOW`, `RELAY_OFF = HIGH`) |
| **通道 0 有水指示灯** | `LED_PIN_CH0` | **13** | 高电平点亮 (`detected == true`) |
| **通道 1 有水指示灯** | `LED_PIN_CH1` | **14** | 高电平点亮 (`detected == true`) |
| **通道 2 有水指示灯** | `LED_PIN_CH2` | **4** | 高电平点亮 (`detected == true`) |
| **阶段 1 指示灯 (空闲)** | `LED_PIN_STAGE_0` | **16** | 高电平点亮 |
| **阶段 2 指示灯 (待稳)** | `LED_PIN_STAGE_1` | **17** | 高电平点亮 |
| **阶段 3 指示灯 (取头样)** | `LED_PIN_STAGE_2` | **25** | 高电平点亮 |
| **阶段 4 指示灯 (延时 1)** | `LED_PIN_STAGE_3` | **26** | 高电平点亮 |
| **阶段 5 指示灯 (取中样)** | `LED_PIN_STAGE_4` | **27** | 高电平点亮 |
| **阶段 6 指示灯 (延时 2)** | `LED_PIN_STAGE_5` | **22** | 高电平点亮 |
| **阶段 7 指示灯 (取尾样)** | `LED_PIN_STAGE_6` | **23** | 高电平点亮 |
| **阶段 8 指示灯 (等信号丢)** | `LED_PIN_STAGE_7` | **32** | 高电平点亮 |
| **阶段 9 指示灯 (排空)** | `LED_PIN_STAGE_8` | **33** | 高电平点亮 |
| **阶段 10 指示灯 (结束)** | `LED_PIN_STAGE_9` | **5** | 高电平点亮（上电默认 HIGH 的 Strapping 引脚，初始化置 LOW） |
| **板载网络状态 LED** | `STATUS_LED_PIN` | **2** | WiFi 未连常灭；WiFi 已连/MQTT 未连 2s 周期闪；WiFi+MQTT 已连 1s 周期闪 |

> 注：10 路阶段指示灯为三通道共享显示：单路活跃时常亮该路阶段；多路并发活跃时每 **3 秒** 轮流切换显示下一个活跃通道的阶段；全空闲时显示 Stage 1。

---

## 3. BLE 接收协议 (Thermal Pulse v2, 16 字节主广播单包)

### 3.1 通道映射 (`src/config.h`)
```cpp
#define SENSOR_MAP_PUMP_0   0   // 物理 Ch0 -> 水泵继电器 0 (通道 1)
#define SENSOR_MAP_PUMP_1   1   // 物理 Ch1 -> 水泵继电器 1 (通道 2)
#define SENSOR_MAP_PUMP_2   2   // 物理 Ch2 -> 水泵继电器 2 (通道 3)
```

### 3.2 厂商自定义数据载荷结构 (共 16 字节)
设备名过滤：`FengBLE`；被动扫描（`setActiveScan(false)`，周期 5s）。

| 字节偏移 | 字段 | 类型 / 字节序 | 编码规则 |
| :---: | :--- | :---: | :--- |
| **0 ~ 1** | Company ID | `uint16_t` LE | `0xFFFF`（`0xFF, 0xFF`） |
| **2** | Protocol Version | `uint8_t` | `0x02` |
| **3 ~ 4** | Ch0 实时温度 | `int16_t` BE | `0.01 ℃/LSB`，`0x8000` 表示 `NAN`（离线） |
| **5 ~ 6** | Ch1 实时温度 | `int16_t` BE | 同上 |
| **7 ~ 8** | Ch2 实时温度 | `int16_t` BE | 同上 |
| **9 ~ 11** | Ch0~2 冷却衰减比 | `uint8_t[3]` | `raw / 200.0f`（0.5%/LSB），`0xFF` 表示 `NAN` |
| **12** | States Byte | `uint8_t` | bit[1:0]=Ch0, bit[3:2]=Ch1, bit[5:4]=Ch2（`0=EMPTY, 1=LIQUID, 2=WAIT, 3=FAULT`）；bit[7:6]=`activeCh` |
| **13** | Flags Byte | `uint8_t` | bit[2:0]=`heating[0..2]`；bit[5:3]=`probeType[0..2]`（`0=STEEL, 1=CERAMIC`）；bit[6]=`busV5Ok`；bit[7]=`calibrating` |
| **14** | Bus 5V 电压 | `uint8_t` | `raw / 20.0f`（0.05 V/LSB） |
| **15** | Sequence Number | `uint8_t` | 递增包序号，用于去重 |

### 3.3 液位判定与 Fail-Safe 超时保护
- **有水判定**：仅当 `state[i] == 1 (LIQUID)` 时判定为有水（`true`）；`EMPTY` / `WAIT` / `FAULT` 均安全置 `false`。
- **离线保护**：超过 **15 秒**未收到有效新 BLE 包时触发 `handleBleTimeout()`，将全部通道复位为无水（`WAIT` / `NAN`）。
- **跨核同步**：BLE 回调（Core 0）与主循环（Core 1）共享数据通过 `portMUX_TYPE` 自旋锁 + 本地快照保护。

---

## 4. 10 步采样与排空状态机 (`SamplingController`)

每个通道独立运行 10 步状态机（**Stage 1 ~ 10**），使用毫秒差 `(millis() - stageStartMs) / 1000UL` 免疫 49.7 天回绕：

| Stage | 中文描述 | 继电器(泵) | 流转条件与时间常量 |
| :---: | :--- | :---: | :--- |
| **1** | 空闲等待 | OFF | 检测到有水（`detected == true`）→ 进入 Stage 2 |
| **2** | 待稳准备 | OFF | 持续有水满 `STABILIZATION_TIME_SEC`（180s）→ 进入 Stage 3；期间失水立即退回 Stage 1 |
| **3** | 正在取头样 | **ON** | 运行满 `pumpWorkTime`（默认 10s）→ 进入 Stage 4 |
| **4** | 第 1 次延时待命 | OFF | 休眠满 `restTime` → 进入 Stage 5 |
| **5** | 正在取中样 | **ON** | 运行满 `pumpWorkTime` → 进入 Stage 6 |
| **6** | 第 2 次延时待命 | OFF | 休眠满 `restTime` → 进入 Stage 7 |
| **7** | 正在取尾样 | **ON** | 运行满 `pumpWorkTime` → 进入 Stage 8 |
| **8** | 采样完成等待排空 | OFF | 连续失水满 `SIGNAL_LOST_TIME_SEC`（180s）→ 进入 Stage 9 |
| **9** | 正在进行管道排空 | **ON** | 必须运行满 `pumpWorkTime`（不可因干管提前打断）→ 进入 Stage 10 |
| **10** | 采样流程结束 | OFF | 传感器变干（`!detected`）或满 `FINISHED_AUTO_RESET_SEC`（600s）→ 复位回 Stage 1 |

- **采样中途失水保护**：在 Stage 3 ~ 7 期间，若连续失水达到 `WATER_LOST_DEBOUNCE_SEC`（15s），提前跳转至 Stage 9 执行管道排空。
- **休眠间隔 `restTime` 动态计算**：
  $$\text{available\_time} = \max(0,\; \text{expectedDuration} \times 0.75 - 180)$$
  $$\text{restTime} = \max\left(0,\; \frac{\text{available\_time} - \text{pumpWorkTime} \times 3}{2}\right)$$
  默认三路 `expectedDuration` 分别为 `5400s`（1.5h）、`7200s`（2.0h）、`2400s`（40m）。
- **相机拍照联动**：任意水泵由关切开（上升沿）时，自动向 `water/photo/take` 发布当前站点名。

---

## 5. MQTT 通信协议 (`{station}` 为站点名，默认 `home`)

### 5.1 发布主题 (Publish)

1. **全量系统与 3 路状态机快照（单一真理源）**：`water/{station}/system/status`（Retain）
   - 触发时机：任意通道阶段跳变 / 有无水变化 / 参数更新 / MQTT 重连时立即上报；此外有任意通道活跃时每 **10 秒**、全空闲时每 **30 秒** 定时上报（`PubSubClient` 缓冲 1536 字节）。
   ```json
   {
     "uptime_seconds": 12345,
     "ble_connected": true,
     "bus_v5": 5.05,
     "bus_v5_ok": true,
     "sensors": [
       {
         "id": 1,
         "active": true,
         "stage": 3,
         "remark": "正在取头样",
         "pump_on": true,
         "on_count": 1,
         "detected": true,
         "expected_dur_sec": 5400,
         "pump_work_sec": 10,
         "rest_time_sec": 1920,
         "stage_start_sec": 12340,
         "dry_elapsed_sec": 0,
         "thermal_state": 1,
         "heating": false,
         "temp_c": 24.35,
         "cool_ratio": 0.412
       }
     ]
   }
   ```
2. **控制平面响应 / 上线通告**：`water/{station}/control/response`
   - 上线：`{"from":"relay","event":"online","status":"ready","name":"home"}`
   - 重启 ACK：`{"cmd_id":"...","from":"relay","action":"restart","status":"accept","event":"restarting","name":"home"}`
3. **拍照联动触发**：`water/photo/take`（非 Retain，载荷为 `{station}` 纯文本）

### 5.2 订阅主题 (Subscribe)

| 主题 | 载荷格式 | 说明 |
| :--- | :--- | :--- |
| `water/{station}/config/duration/+` | 浮点数（分钟） | 更新指定通道（`1..3`）预期总时长并写入 NVS |
| `water/{station}/config/pump_time/+` | 浮点数（秒） | 更新指定通道（`1..3`）单次泵动作时长并写入 NVS |
| `water/{station}/control` | JSON | 统一控制平面：`{"target":"relay"\|"all","action":"restart","cmd_id":"..."}`（开机 15s 冷却期内忽略重启） |

---

## 6. 内置 Web 配网与监控接口

- **热点模式**：固定运行 `WIFI_AP_STA` 双模（含防退回检测），默认热点 `AP_Relay` / `12344321`，HTTP 端口 `80`。
- **NVS 持久化**：通过 `Preferences` 存储于 `"sensor_map"` 命名空间，使用显式版本号 `NVS_CONFIG_VERSION = 1` 控制出厂初始化，日常重烧固件保留现场配置。
- **REST API**：
  - `GET /`：内置单页监控与配置前端（PROGMEM）
  - `GET /api/data`：实时 WiFi/MQTT 状态、5V 母线电压、三路传感器与三路水泵状态
  - `GET /api/sysconfig` / `POST /api/sysconfig`：读写 WiFi、站点名与 MQTT 配置（修改后立即热生效，无需重启）
  - `GET /api/paramconfig` / `POST /api/paramconfig`：读写三路预计流量时间（分钟）与水泵动作时长（秒）
  - `GET /api/scan`：扫描附近 WiFi 热点并按 RSSI 降序返回前 15 个
