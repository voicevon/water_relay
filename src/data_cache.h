#pragma once

#include <Arduino.h>

// ============================================================
//  3路热脉冲传感器输入数据缓存结构 (Thermal Pulse v2)
// ============================================================
struct SensorCache {
    float   temp_c;     // 实时温度 (℃, NAN = 离线)
    float   cool_ratio; // 冷却衰减比 (0.0~1.0, NAN = 未出结果)
    uint8_t state;      // 0=EMPTY, 1=LIQUID, 2=WAIT, 3=FAULT
    bool    heating;    // 是否正在加热
    uint8_t probe_type; // 0=STEEL, 1=CERAMIC
    bool    detected;   // 是否有水 (仅 state == 1 时为 true)
};

// ============================================================
//  3路继电器/水泵状态缓存结构
// ============================================================
struct RelayCache {
    bool     active;          // 采样是否运行
    int      stage;           // 状态机当前阶段 (1-10)
    bool     pump_on;         // 水泵是否开启
    int      on_count;        // 本周期累计开启次数
    bool     detected;        // 对应传感器是否有水
    bool     manual_test;     // 是否正在手动测试水泵
    uint32_t test_remain_sec; // 手动测试剩余秒数 (0 表示未测试)
};

void data_cache_update_sensor(int idx, float temp_c, float cool_ratio,
                              uint8_t state, bool heating, uint8_t probe_type, bool detected);
void data_cache_update_bus_v5(float bus_v5, bool bus_v5_ok);
void data_cache_update_relay(int idx, bool active, int stage,
                             bool pump_on, int on_count, bool detected,
                             bool manual_test, uint32_t test_remain_sec);

const SensorCache& data_cache_get_sensor(int idx);
const RelayCache&  data_cache_get_relay(int idx);
float              data_cache_get_bus_v5();
bool               data_cache_get_bus_v5_ok();
