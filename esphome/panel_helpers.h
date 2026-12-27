#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <ctime>
#include <string>
#include <string_view>

#include "esphome/core/time.h"

namespace waveshare_panel {

inline constexpr const char *MISSING = "—";

class AutoBacklight {
 public:
  // ESPHome интерполирует светлоту L*/100, а не физический уровень ШИМ.
  float lightness() const { return off_ ? 0.f : target_; }
  void toggle() { off_ = !off_; }

  static float pwm(float lightness) {
    if (lightness <= 0.f)
      return 0.f;
    const float f = (100.f * lightness + 16.f) / 116.f;
    const float luminance = lightness <= 0.08f ? lightness / 9.032963f : f * f * f;
    return PWM_FLOOR + (1.f - PWM_FLOOR) * luminance;
  }

  bool update(float lux) {
    if (!std::isfinite(lux) || lux < 0.f)
      return false;

    // Первое измерение заполняет историю. Медиана отсекает одиночные всплески.
    if (previous_ < 0.f)
      previous_ = older_ = lux;
    const float filtered = std::clamp(lux, std::min(previous_, older_), std::max(previous_, older_));
    older_ = previous_;
    previous_ = lux;

    const float next = curve(filtered);
    // Внутри диапазона игнорируем дрожание меньше 0,5 единицы L*.
    if (next == target_ || (filtered > POINTS.front().lux && filtered < POINTS.back().lux &&
                            std::abs(next - target_) < 0.005f))
      return false;
    target_ = next;
    return !off_;
  }

 private:
  static constexpr float PWM_FLOOR = 0.20f;
  struct Point {
    float lux;
    float duty;
  };
  // Опорные точки по возрастанию освещённости. ШИМ задан в долях единицы.
  static constexpr std::array<Point, 5> POINTS{{
      {0.32f, 0.22f},
      {15.f, 0.28f},
      {33.f, 0.34f},
      {90.f, 0.50f},
      {200.f, 1.f},
  }};

  static float to_lightness(float duty) {
    // Все опорные точки находятся на кубической ветви CIE L*.
    return 1.16f * std::cbrt((duty - PWM_FLOOR) / (1.f - PWM_FLOOR)) - 0.16f;
  }

  static float curve(float lux) {
    if (lux <= POINTS.front().lux)
      return to_lightness(POINTS.front().duty);
    for (std::size_t i = 1; i < POINTS.size(); ++i) {
      const auto &a = POINTS[i - 1];
      const auto &b = POINTS[i];
      if (lux < b.lux) {
        const float t = std::log(lux / a.lux) / std::log(b.lux / a.lux);
        const float start = to_lightness(a.duty);
        return start + t * (to_lightness(b.duty) - start);
      }
    }
    return to_lightness(POINTS.back().duty);
  }

  float target_{to_lightness(POINTS.front().duty)};
  float previous_{-1.f};
  float older_{-1.f};
  bool off_{false};
};

inline AutoBacklight backlight;

inline std::string measurement(float value, int decimals, const char *suffix = "") {
  if (!std::isfinite(value))
    return MISSING;
  char number[32];
  std::snprintf(number, sizeof(number), "%.*f%s", decimals, value, suffix);
  std::string result{number};
  if (const auto dot = result.find('.'); dot != std::string::npos)
    result[dot] = ',';
  return result;
}

inline std::string voc_measurement(float value) {
  auto result = measurement(value, std::abs(value) < 10.0f ? 3 : 1);
  if (result.find(',') != std::string::npos) {
    result.erase(result.find_last_not_of('0') + 1);
    if (result.back() == ',')
      result.pop_back();
  }
  return result;
}

inline std::string yandex_condition(std::string_view state) {
  static constexpr struct {
    std::string_view state;
    const char *label;
  } conditions[] = {
      {"clear", "Ясно"},
      {"partly_cloudy", "Малооблачно"},
      {"cloudy", "Облачно с прояснениями"},
      {"overcast", "Пасмурно"},
      {"light_rain", "Небольшой дождь"},
      {"rain", "Дождь"},
      {"heavy_rain", "Сильный дождь"},
      {"showers", "Ливень"},
      {"sleet", "Дождь со снегом"},
      {"light_snow", "Небольшой снег"},
      {"snow", "Снег"},
      {"snowfall", "Снегопад"},
      {"hail", "Град"},
      {"thunderstorm", "Гроза"},
      {"thunderstorm_with_rain", "Гроза с дождём"},
      {"thunderstorm_with_hail", "Гроза с градом"},
  };
  for (const auto &condition : conditions)
    if (condition.state == state)
      return condition.label;
  return MISSING;
}

inline bool available(std::string_view state) {
  return !state.empty() && state != "unknown" && state != "unavailable" && state != "None";
}

inline std::string wind(float speed, float bearing, std::string_view unit) {
  if (!std::isfinite(speed))
    return MISSING;
  auto result = measurement(speed, 1);
  if (unit == "m/s")
    unit = "м/с";
  else if (unit == "km/h")
    unit = "км/ч";
  if (available(unit)) {
    result += ' ';
    result += unit;
  }
  if (speed > 0 && std::isfinite(bearing)) {
    static constexpr const char *directions[] = {"С", "СВ", "В", "ЮВ", "Ю", "ЮЗ", "З", "СЗ"};
    const float degrees = std::fmod(bearing, 360.0f);
    const int index = static_cast<int>(std::floor(degrees / 45.0f + 0.5f) + 8) % 8;
    result += " · ";
    result += directions[index];
  }
  return result;
}

// Home Assistant supplies timestamp states as ISO 8601 with a UTC offset.
inline std::time_t parse_ha_timestamp(std::string_view state) {
  if (state.size() < 20 || state[10] != 'T')
    return 0;
  std::string date_time{state.substr(0, 19)};
  date_time[10] = ' ';
  esphome::ESPTime time{};
  if (!esphome::ESPTime::strptime(date_time.data(), date_time.size(), time))
    return 0;
  time.recalc_timestamp_utc(false);
  if (time.timestamp <= 0)
    return 0;

  // The fractional part does not affect the displayed minutes.
  const auto zone_start = state.find_first_of("Z+-", 19);
  if (zone_start == state.npos)
    return 0;
  const auto zone = state.substr(zone_start);
  if (zone == "Z")
    return time.timestamp;
  if (zone.size() != 6 || zone[3] != ':')
    return 0;
  for (const auto index : {1, 2, 4, 5})
    if (zone[index] < '0' || zone[index] > '9')
      return 0;
  const int hours = (zone[1] - '0') * 10 + (zone[2] - '0');
  const int minutes = (zone[4] - '0') * 10 + (zone[5] - '0');
  if (hours >= 24 || minutes >= 60)
    return 0;
  const int offset = hours * 3600 + minutes * 60;
  return time.timestamp + (zone.front() == '-' ? offset : -offset);
}

inline std::string countdown(std::string_view state, const esphome::ESPTime &now) {
  if (!now.is_valid())
    return MISSING;
  const auto target = parse_ha_timestamp(state);
  if (target < now.timestamp)
    return MISSING;
  const auto minutes = static_cast<unsigned long>((target - now.timestamp + 59) / 60);
  char text[32];
  if (minutes >= 60)
    std::snprintf(text, sizeof(text), "%lu ч %02lu мин", minutes / 60, minutes % 60);
  else
    std::snprintf(text, sizeof(text), "%lu мин", minutes);
  return text;
}

}  // namespace waveshare_panel
