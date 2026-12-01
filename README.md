# water_relay

基于 **ESP32** 的水采样控制与智能网关节点，负责接收热脉冲液位传感器（`water_sensor_thermal`）的 **Thermal Pulse v2** BLE 广播数据，运行 3 路独立的 **10 步采样与排空状态机**，驱动 3 路水泵继电器与 13 路状态指示灯，并提供 WiFi/MQTT 远程监控、远程重启控制及内置 Web 配网管理界面。

---

## 核心功能

- **BLE 被动监听 (Thermal Pulse v2)**：接收设备名 `FengBLE` 的 16 字节紧凑主广播单包，支持 3 路温度、冷却衰减比、液位态、加热态及 5V 母线电压解包；超过 15 秒无新包自动 Fail-Safe 复位为无水态。
- **3 路独立 10 步采样状态机 (Stage 1 ~ 10)**：支持待稳（180s）、三次采样与动态休眠间隔计算、采样中途 15s 连续失水防抖、采样完成后连续失水 180s 触发管道排空及 10 分钟自动复位。
- **WiFi / MQTT 智能网关 (`ESP32SmartGateway`)**：`AP_STA` 双模共存，WiFi 指数退避重连，后台 FreeRTOS 任务异步 DNS 解析与 MQTT 连接，支持状态上报、参数下发、拍照联动及远程重启。
- **内置 Web 配置与监控 (`AP_Relay`)**：默认热点 `AP_Relay`（密码 `12344321`），访问 `http://192.168.4.1`（或 STA IP）可查看三路实时状态、修改 WiFi/MQTT/站点配置（热生效）与采样参数，持久化存储于 NVS。

---

## 目录结构

```text
water_relay/
├── platformio.ini                   # PlatformIO 构建配置 (esp32dev, huge_app)
├── docs/
│   ├── prd.md                       # 产品需求与协议规格文档 (SSOT)
│   └── plans/                       # 历史设计方案归档
├── lib/
│   └── ESP32SmartGateway/           # 内置 WiFi + MQTT + BLE 异步网关库
└── src/
    ├── main.cpp                     # 主入口、GPIO 驱动、跨核快照与 MQTT 联动
    ├── config.h                     # 引脚映射、时间常量与出厂默认配置
    ├── SamplingController.h/.cpp    # 10 步采样与排空状态机
    ├── web_config.h/.cpp            # AP_STA 防回退与 REST API 服务
    ├── nvs_config.h/.cpp            # NVS 配置持久化（版本号控制）
    ├── data_cache.h/.cpp            # Web 监控数据缓存层
    └── index_html.h                 # 内置暗色单页 Web 前端 (PROGMEM)
```

---

## 构建与烧录

使用 PlatformIO CLI：

```bash
# 编译固件
pio run -d water_relay

# 烧录固件
pio run -d water_relay -t upload

# 打开串口监视器 (115200 bps)
pio device monitor -d water_relay -b 115200
```

> 详细硬件引脚表、BLE 16 字节协议定义、状态机流转规则及 MQTT/Web API 规范请查阅 [docs/prd.md](docs/prd.md)。
