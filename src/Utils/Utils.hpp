#pragma once
#include <Geode/Geode.hpp>
#include <asp/time.hpp>

namespace TimeToSleep::Utils {
    static constexpr std::array<const char*, 7> kSettingNames { //tm_wday is sunday -> saturday, 0 -> 6 (so sunday at front)
        "bedtime-sun", "bedtime-mon", "bedtime-tue", "bedtime-wed", "bedtime-thur", "bedtime-fri", "bedtime-sat"
    };

    asp::SystemTime GetNextBedtime();
    asp::SystemTime MinutesFromPoint(const std::time_t point, const int minutes);
    asp::SystemTime MinutesFromNow(const int minutes);
}
