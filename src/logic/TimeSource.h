// t-NES: where the clock time comes from (GPL-3.0)
#pragma once

bool timeValid(int localYear); // the clock has been set (year >= 2026)

enum class ClockAction : unsigned char { UseSystemTime, TryWifi, NoTime };
// systemTimeValid: T-Boot set the clock before starting the slot (survives the restart)
ClockAction clockAction(bool systemTimeValid, bool underTBoot, bool tbootWifiOn, bool haveSsid);
