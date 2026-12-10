#pragma once
#include <stdint.h>
#include <math.h>

// Pure C++ control model. No Arduino/FreeRTOS dependencies; host-testable.
namespace greenhouse
{
  enum LedColor : uint8_t
  {
    LED_OFF = 0,
    LED_GREEN = 1,
    LED_YELLOW = 2,
    LED_RED = 3
  };
  enum SafetyFlags : uint8_t
  {
    SAFETY_TEMP_INVALID = 1 << 0,
    SAFETY_SOIL_INVALID = 1 << 1,
    SAFETY_PUMP_TIMEOUT = 1 << 2
  };
}

class GreenhouseControlLogic
{
public:
  bool auto_mode = false; // false = MANUAL (khớp mặc định của Gateway/CoreIOT)
  bool pump_on = false;
  bool fan_on = false;
  bool pump_timeout_latched = false;

  // Ngưỡng AUTO: khớp giá trị mặc định của CoreIOT (temp_threshold / soil_threshold).
  float temp_threshold = 35.0f; // Quạt BẬT khi temp > ngưỡng, TẮT khi temp <= ngưỡng - 1
  uint8_t soil_threshold = 38;  // Bơm BẬT khi soil < ngưỡng, TẮT khi soil >= ngưỡng + 3

  greenhouse::LedColor led = greenhouse::LED_OFF;
  uint8_t safety_flags = greenhouse::SAFETY_TEMP_INVALID | greenhouse::SAFETY_SOIL_INVALID;

  static const uint32_t MAX_PUMP_ON_MS = 10000U;
  static const uint32_t MIN_PUMP_OFF_MS = 60000U;
  static const int SOIL_HYSTERESIS = 3;
  static float fan_hysteresis() { return 1.0f; }

  // Áp dụng 1 lệnh từ Center (struct_command gồm đủ 3 trường: auto + bơm + quạt).
  // - AUTO : bơm/quạt do ngưỡng quyết định, 2 trường bơm/quạt chỉ là bản "echo" nên bỏ qua.
  // - MANUAL: áp dụng đúng bơm/quạt được yêu cầu. Khi chuyển AUTO->MANUAL, lệnh của Center
  //   mang đúng trạng thái đã báo lên Web nên thiết bị giữ nguyên, không bị giật.
  void apply_remote(bool want_auto, bool want_pump, bool want_fan, bool soil_valid, uint32_t now_ms)
  {
    if (want_auto)
    {
      auto_mode = true;
      pump_timeout_latched = false;
      return;
    }
    auto_mode = false;
    pump_timeout_latched = false;
    manual_pump(want_pump, soil_valid, now_ms);
    manual_fan(want_fan);
  }

  bool manual_pump(bool value, bool soil_valid, uint32_t now_ms)
  {
    (void)soil_valid;
    if (auto_mode)
      return false;
    if (!value)
    {
      stop_pump(now_ms);
      pump_timeout_latched = false;
      return true;
    }
    pump_timeout_latched = false;
    if (pump_on)
      return true;
    start_pump(now_ms);
    return true;
  }

  bool manual_fan(bool value)
  {
    if (auto_mode)
      return false;
    fan_on = value;
    return true;
  }

  void update(float temp, bool temp_valid, int soil, bool soil_valid, uint32_t now_ms)
  {
    safety_flags = 0;
    if (!temp_valid || !isfinite(temp))
    {
      led = greenhouse::LED_OFF;
      safety_flags |= greenhouse::SAFETY_TEMP_INVALID;
      if (auto_mode)
        fan_on = false;
    }
    else
    {
      const float difference = fabsf(temp - temp_threshold);
      led = difference <= 2.0f ? greenhouse::LED_GREEN : difference <= 5.0f ? greenhouse::LED_YELLOW
                                                                            : greenhouse::LED_RED;
      if (auto_mode)
      {
        // Chỉ làm mát khi nóng hơn mục tiêu, không bật quạt khi trời lạnh.
        if (temp > temp_threshold)
          fan_on = true;
        else if (temp <= temp_threshold - fan_hysteresis())
          fan_on = false;
      }
    }

    if (!soil_valid || soil < 0 || soil > 100)
    {
      safety_flags |= greenhouse::SAFETY_SOIL_INVALID;
      if (auto_mode)
        stop_pump(now_ms);
    }
    else
    {
      if (soil >= soil_threshold + SOIL_HYSTERESIS)
      {
        pump_timeout_latched = false; // Real moisture recovery re-arms AUTO.
      }
      if (auto_mode)
      {
        if (pump_on && soil >= soil_threshold + SOIL_HYSTERESIS)
          stop_pump(now_ms);
        else if (!pump_on && soil < soil_threshold && !pump_timeout_latched &&
                 (!has_stopped || now_ms - stopped_at_ms >= MIN_PUMP_OFF_MS))
        {
          start_pump(now_ms);
        }
      }
    }

    if (pump_on && now_ms - started_at_ms >= MAX_PUMP_ON_MS)
    {
      stop_pump(now_ms);
      pump_timeout_latched = true;
    }
    if (pump_timeout_latched)
      safety_flags |= greenhouse::SAFETY_PUMP_TIMEOUT;
  }

private:
  uint32_t started_at_ms = 0;
  uint32_t stopped_at_ms = 0;
  bool has_stopped = false;
  void start_pump(uint32_t now_ms)
  {
    pump_on = true;
    started_at_ms = now_ms;
  }
  void stop_pump(uint32_t now_ms)
  {
    if (pump_on)
    {
      pump_on = false;
      stopped_at_ms = now_ms;
      has_stopped = true;
    }
  }
};
