#include "SamplingController.h"

SamplingController::SamplingController(int chId, int rPin, int lPin, uint32_t defaultDur) 
    : id(chId), relayPin(rPin), ledPin(lPin), expectedDuration(defaultDur), 
      pumpWorkTime(DEFAULT_PUMP_WORK_SEC), safetyFactor(DEFAULT_SAFETY_FACTOR),
      currentStage(1), active(false), isDetected(false), lastPumpState(false),
      onCount(0), offCount(0), stageStartTime(millis() / 1000), restTime(0),
      stageStartMs(millis()), isDryTracking(false), dryStartMs(0) {
    calculateStages();
}

void SamplingController::updateParameters(uint32_t newDur, uint32_t newPumpTime) {
    expectedDuration = newDur;
    pumpWorkTime = newPumpTime;
    calculateStages();
}

bool SamplingController::update(bool detected) {
    isDetected = detected;
    uint32_t nowMs = millis();
    uint32_t elapsed = (nowMs - stageStartMs) / 1000UL;

    // 统计连续失水持续时间（毫秒差天然免疫 32 位回绕）
    uint32_t dryElapsedSec = 0;
    if (!detected) {
        if (!isDryTracking) {
            isDryTracking = true;
            dryStartMs = nowMs;
        }
        dryElapsedSec = (nowMs - dryStartMs) / 1000UL;
    } else {
        isDryTracking = false;
    }

    bool hasTransitioned = false;

    // 1. 水流消失时的保护与排空触发
    if (!detected) {
        if (currentStage == 2) {
            // 待稳期水流消失，直接退回 Stage 1
            transitionTo(1, nowMs);
            hasTransitioned = true;
        } 
        else if (currentStage >= 3 && currentStage <= 7) {
            // 采样中途连续失水达防抖时长后，提前跳转到 Stage 9 进行管道排空
            if (dryElapsedSec >= WATER_LOST_DEBOUNCE_SEC) {
                transitionTo(9, nowMs);
                hasTransitioned = true;
            }
        }
        else if (currentStage == 8) {
            // 采样完成等待信号丢失：连续失水满 SIGNAL_LOST_TIME_SEC 后触发 Stage 9 排空
            if (dryElapsedSec >= SIGNAL_LOST_TIME_SEC) {
                transitionTo(9, nowMs);
                hasTransitioned = true;
            }
        }
        else if (currentStage == 10) {
            // 结束后传感器变干，复位回到 Stage 1
            transitionTo(1, nowMs);
            hasTransitioned = true;
        }
        // Stage 9 必须跑满排空时间，不在此处进行干认
    }

    // 2. 正常时间与信号触发状态机
    if (!hasTransitioned) {
        switch (currentStage) {
            case 1:
                if (detected) transitionTo(2, nowMs);
                break;
            case 2:
                if (elapsed >= STABILIZATION_TIME_SEC) transitionTo(3, nowMs);
                break;
            case 3:
                if (elapsed >= pumpWorkTime) transitionTo(4, nowMs);
                break;
            case 4:
                if (elapsed >= restTime) transitionTo(5, nowMs);
                break;
            case 5:
                if (elapsed >= pumpWorkTime) transitionTo(6, nowMs);
                break;
            case 6:
                if (elapsed >= restTime) transitionTo(7, nowMs);
                break;
            case 7:
                if (elapsed >= pumpWorkTime) transitionTo(8, nowMs);
                break;
            case 8:
                // 由上方连续失水满 SIGNAL_LOST_TIME_SEC 触发进入 Stage 9
                break;
            case 9:
                if (elapsed >= pumpWorkTime) transitionTo(10, nowMs);
                break;
            case 10:
                // 等待 !detected 触发复位，或满 FINISHED_AUTO_RESET_SEC 后自动返回 Stage 1
                if (elapsed >= FINISHED_AUTO_RESET_SEC) {
                    transitionTo(1, nowMs);
                }
                break;
        }
    }

    // 确认水泵开启状态 (Stage 3, 5, 7, 9 开启)
    bool needsPump = (currentStage == 3 || currentStage == 5 || currentStage == 7 || currentStage == 9);
    
    // 状态更新守卫
    if (needsPump != lastPumpState) {
        lastPumpState = needsPump;
        if (needsPump) onCount++;
        else offCount++;
    }

    return needsPump;
}

void SamplingController::transitionTo(int targetStage, uint32_t nowMs) {
    currentStage = targetStage;
    stageStartMs = nowMs;
    stageStartTime = nowMs / 1000UL;
    isDryTracking = false;
    active = (currentStage > 1 && currentStage < 10);
}

void SamplingController::calculateStages() {
    int32_t available_time = (int32_t)(expectedDuration * safetyFactor) - STABILIZATION_TIME_SEC;
    if (available_time < 0) available_time = 0;
    
    int32_t rTime = (available_time - (int32_t)pumpWorkTime * 3) / 2;
    if (rTime < 0) rTime = 0;
    
    restTime = (uint32_t)rTime;
}

uint32_t SamplingController::getDryElapsedSec(uint32_t nowMs) const {
    if (!isDryTracking) return 0;
    return (nowMs - dryStartMs) / 1000UL;
}
