#pragma once
#include <Geode/Geode.hpp>
#include <asp/time.hpp>

namespace TimeToSleep::Utils {
    geode::Result<asp::SystemTime> GetNextBedtime(const std::string& bedtimeStr);
    asp::SystemTime MinutesFromNow(const uint32_t minutes);
}
