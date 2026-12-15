#pragma once
// Helpers for front-door.yaml: Home Assistant weather conditions -> label / Material Design icon.
// The icon glyphs must also be listed in the yaml's mdi_weather font.
#include <cstdio>
#include <string>
#include <ArduinoJson.h>
#include "esphome/core/log.h"

// The JSON object a response_template produced, wherever Home Assistant put it: the response
// itself, nested under "response", or delivered as a JSON string. Logs the raw reply.
inline JsonObjectConst front_door_unwrap(JsonObjectConst response, JsonDocument &scratch, const char *what) {
  std::string raw;
  serializeJson(response, raw);
  ESP_LOGI("front_door", "%s raw response: %.300s", what, raw.c_str());
  JsonVariantConst inner = response["response"];
  if (inner.is<JsonObjectConst>()) return inner.as<JsonObjectConst>();
  if (inner.is<const char *>()) {
    if (deserializeJson(scratch, inner.as<const char *>()) == DeserializationError::Ok)
      return scratch.as<JsonObjectConst>();
  }
  return response;
}

inline std::string cond_text(const std::string &c) {
  if (c == "sunny") return "Sunny";
  if (c == "clear-night") return "Clear";
  if (c == "partlycloudy") return "Partly cloudy";
  if (c == "cloudy") return "Cloudy";
  if (c == "fog") return "Fog";
  if (c == "hail") return "Hail";
  if (c == "lightning") return "Thunderstorms";
  if (c == "lightning-rainy") return "Thunderstorms";
  if (c == "pouring") return "Heavy rain";
  if (c == "rainy") return "Rain";
  if (c == "snowy") return "Snow";
  if (c == "snowy-rainy") return "Rain and snow";
  if (c == "windy" || c == "windy-variant") return "Windy";
  if (c == "exceptional") return "Warning";
  return "";
}

inline std::string cond_icon(const std::string &c) {
  if (c == "sunny") return "\U000F0599";
  if (c == "clear-night") return "\U000F0594";
  if (c == "partlycloudy") return "\U000F0595";
  if (c == "cloudy") return "\U000F0590";
  if (c == "fog") return "\U000F0591";
  if (c == "hail") return "\U000F0592";
  if (c == "lightning") return "\U000F0593";
  if (c == "lightning-rainy") return "\U000F067E";
  if (c == "pouring") return "\U000F0596";
  if (c == "rainy") return "\U000F0597";
  if (c == "snowy") return "\U000F0598";
  if (c == "snowy-rainy") return "\U000F067F";
  if (c == "windy") return "\U000F059D";
  if (c == "windy-variant") return "\U000F059D";
  if (c == "exceptional") return "\U000F05D6";
  return "";
}

// ---- Appliances ----------------------------------------------------------------------------
// LG ThinQ current_status: anything but these idle states means a cycle is under way
// (running, rinsing, spinning, drying, cooling, detecting, pause, ...).
inline bool front_door_lg_running(const std::string &s) {
  return !(s.empty() || s == "unknown" || s == "unavailable" || s == "initial" || s == "power_off" ||
           s == "end" || s == "sleep" || s == "error" || s == "reserved");
}

// Home Connect operation_state: a programme is under way while running or paused.
inline bool front_door_hc_running(const std::string &s) { return s == "run" || s == "pause"; }

// Days since 1970-01-01 for a civil date (Howard Hinnant's days_from_civil).
inline long front_door_days_from_civil(int y, int m, int d) {
  y -= m <= 2;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned) (y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long) doe - 719468;
}

// An HA timestamp state ("2026-12-15T04:42:10+00:00", fractions and other offsets allowed) as
// Unix seconds, or -1 if it isn't one.
inline long front_door_iso_to_epoch(const std::string &s) {
  int y, mo, d, h, mi, se;
  if (sscanf(s.c_str(), "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &se) != 6) return -1;
  long t = front_door_days_from_civil(y, mo, d) * 86400L + h * 3600L + mi * 60L + se;
  size_t p = s.find_first_of("+-Z", 19);
  if (p != std::string::npos && s[p] != 'Z') {
    int oh = 0, om = 0;
    sscanf(s.c_str() + p + 1, "%d:%d", &oh, &om);
    long off = oh * 3600L + om * 60L;
    t += s[p] == '+' ? -off : off;
  }
  return t;
}

// "h:mm" left until `finish`, or "--:--" when not running or the time isn't known.
inline std::string front_door_time_left(bool running, const std::string &finish, long now) {
  if (!running || now <= 0) return "--:--";
  long end = front_door_iso_to_epoch(finish);
  if (end <= 0) return "--:--";
  long m = (end - now + 59) / 60;
  if (m < 0) m = 0;
  char b[16];
  snprintf(b, sizeof(b), "%ld:%02ld", m / 60, m % 60);
  return b;
}
