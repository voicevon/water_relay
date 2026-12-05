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
 * @param manual_test 是否处于手动测试中
 * @param test_remain_sec 手动测试剩余秒数
 */
void web_config_update_relay(int idx, bool active, int stage, bool pump_on, int on_count,
                             bool detected, bool manual_test, uint32_t test_remain_sec);

/**
 * @brief 查询并更新指定通道的手动测试状态（自动处理 15 秒超时关闭）
 * @param idx 通道索引 (0-2)
 * @param nowMs 当前 millis() 时间戳
 * @param remainSecOut 可选，输出剩余秒数（未运行为 0）
 * @return true 表示该通道当前处于手动测试开启状态
 */
bool web_config_poll_manual_test(int idx, uint32_t nowMs, uint32_t* remainSecOut = nullptr);

