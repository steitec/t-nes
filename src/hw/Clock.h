// t-NES: clock time for save state labels: from T-Boot, or briefly via T-Boot's WiFi (GPL-3.0)
#pragma once

namespace Clock {
void begin(); // TZ; if the clock is not set and T-Boot's WiFi is on: NTP attempt in the background (max. 10 s)
void abort(); // when a game starts: ends the attempt; returns when the WiFi is off
bool valid();
} // namespace Clock
