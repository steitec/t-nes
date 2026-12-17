// t-NES: where the clock time comes from (GPL-3.0)
#include "TimeSource.h"

bool timeValid(int localYear) { return localYear >= 2026; }

ClockAction clockAction(bool systemTimeValid, bool underTBoot, bool tbootWifiOn, bool haveSsid) {
  if (systemTimeValid) {
    return ClockAction::UseSystemTime;
  }
  if (underTBoot && tbootWifiOn && haveSsid) {
    return ClockAction::TryWifi;
  }
  return ClockAction::NoTime;
}
