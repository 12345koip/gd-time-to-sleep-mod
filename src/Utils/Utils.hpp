#pragma once
#include <Geode/Geode.hpp>
#include <asp/time.hpp>

namespace TimeToSleep::Utils {
    geode::Result<asp::SystemTime> GetNextBedtime(const std::string& bedtimeStr);
    asp::SystemTime MinutesFromPoint(const std::time_t point, const int minutes);
    asp::SystemTime MinutesFromNow(const int minutes);
}
