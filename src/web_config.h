#pragma once

#include <Arduino.h>
#include "nvs_config.h"

/**
 * @brief 初始化 Web Server 及其 AP 模式，加载 NVS 中的 WiFi 配置
 */
void web_config_init();

/**
 * @brief 在主循环中驱动 Web Server 客户端请求及 AP_STA 模式防退回
 */
void web_config_loop();

/**
 * @brief 更新指定物理通道的实时热脉冲传感器数据，供网页 API 查询
 */
void web_config_update_sensor(int idx, float temp_c, float cool_ratio,
                              uint8_t state, bool heating, uint8_t probe_type, bool detected);
void web_config_update_bus_v5(float bus_v5, bool bus_v5_ok);

/**
 * @brief 更新继电器/水泵通道的实时状态，供网页 API 查询
 * @param idx 通道索引 (0-2)
 * @param active 采样是否正在运行
 * @param stage 当前状态机阶段 (1-10)
 * @param pump_on 水泵是否正在运转
 * @param on_count 开机以来累计开启次数
 * @param detected 对应的传感器是否有水
 */
void web_config_update_relay(int idx, bool active, int stage, bool pump_on, int on_count, bool detected);

