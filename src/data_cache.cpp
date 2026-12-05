#include "data_cache.h"
#include <math.h>

static SensorCache s_sensor_cache[3] = {
    { NAN, NAN, 2, false, 0, false },
    { NAN, NAN, 2, false, 0, false },
    { NAN, NAN, 2, false, 0, false }
};
static RelayCache  s_relay_cache[3]  = {0};
static float       s_bus_v5          = 0.0f;
static bool        s_bus_v5_ok       = true;

void data_cache_update_sensor(int idx, float temp_c, float cool_ratio,
                              uint8_t state, bool heating, uint8_t probe_type, bool detected) {
    if (idx < 0 || idx >= 3) return;
    s_sensor_cache[idx].temp_c     = temp_c;
    s_sensor_cache[idx].cool_ratio = cool_ratio;
    s_sensor_cache[idx].state      = state;
    s_sensor_cache[idx].heating    = heating;
    s_sensor_cache[idx].probe_type = probe_type;
    s_sensor_cache[idx].detected   = detected;
}

void data_cache_update_bus_v5(float bus_v5, bool bus_v5_ok) {
    s_bus_v5    = bus_v5;
    s_bus_v5_ok = bus_v5_ok;
}

void data_cache_update_relay(int idx, bool active, int stage,
                             bool pump_on, int on_count, bool detected,
                             bool manual_test, uint32_t test_remain_sec) {
    if (idx < 0 || idx >= 3) return;
    s_relay_cache[idx].active          = active;
    s_relay_cache[idx].stage           = stage;
    s_relay_cache[idx].pump_on         = pump_on;
    s_relay_cache[idx].on_count        = on_count;
    s_relay_cache[idx].detected        = detected;
    s_relay_cache[idx].manual_test     = manual_test;
    s_relay_cache[idx].test_remain_sec = test_remain_sec;
}

const SensorCache& data_cache_get_sensor(int idx) {
    if (idx < 0 || idx >= 3) idx = 0;
    return s_sensor_cache[idx];
}

const RelayCache& data_cache_get_relay(int idx) {
    if (idx < 0 || idx >= 3) idx = 0;
    return s_relay_cache[idx];
}

float data_cache_get_bus_v5() {
    return s_bus_v5;
}

bool data_cache_get_bus_v5_ok() {
    return s_bus_v5_ok;
}
