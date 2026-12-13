#include "Utils.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

Result<asp::SystemTime> Utils::GetNextBedtime(const std::string& bedtimeStr) {
    const auto parts = geode::utils::string::split(bedtimeStr, ":");
    const auto hourRes = geode::utils::numFromString<int>(parts[0]);
    const auto minRes = geode::utils::numFromString<int>(parts[1]);

    if (hourRes.isErr() || minRes.isErr())
        return Err("could not convert hours and/or minutes to integers!");


    //next bedtime is today or tomorrow (no way someone is genuinely leaving gd open for a day
    //but better be safe than sorry lmao)
    const auto now = asp::SystemTime::now();
    auto bedtimePoint = asp::localtime(now.to_time_t());
    bedtimePoint.tm_hour = hourRes.unwrap();
    bedtimePoint.tm_min = minRes.unwrap();
    bedtimePoint.tm_sec = 0;
    bedtimePoint.tm_isdst = -1;


    auto deadline = asp::SystemTime::fromUnix(std::mktime(&bedtimePoint));
    if (deadline <= now) {
        ++bedtimePoint.tm_mday;
        deadline = asp::SystemTime::fromUnix(std::mktime(&bedtimePoint));
    }

    return Ok(deadline);
}

asp::SystemTime Utils::MinutesFromPoint(const std::time_t point, const uint32_t minutes) {
    return asp::SystemTime::fromUnix(point + (minutes * 60));
}

asp::SystemTime Utils::MinutesFromNow(const uint32_t minutes) {
    return Utils::MinutesFromPoint(asp::SystemTime::now().to_time_t(), minutes);
}