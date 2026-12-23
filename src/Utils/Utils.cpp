#include "Utils.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;



static std::pair<int, int> parseTimeString(const std::string& str) { //no result bc setting regex validates, thanks
    const auto parts = geode::utils::string::split(str, ":");
    const auto hourRes = geode::utils::numFromString<int>(parts[0]);
    const auto minRes = geode::utils::numFromString<int>(parts[1]);

    if (hourRes.isErr() || minRes.isErr()) {
        log::warn("could not parse time string. defaulting to midnight");
        return std::make_pair(0, 0);
    }

    return std::make_pair(hourRes.unwrap(), minRes.unwrap());
}

//bedtime for day beginning (today + night offset)
static asp::SystemTime bedtimeForNight(const std::tm& today, const int nightOffset) {
    const auto weekday = (today.tm_wday + nightOffset + 7) % 7;
    const auto [hours, mins] = parseTimeString(
        Mod::get()->getSettingValue<std::string>(Utils::kSettingNames[weekday])
    );

    auto bedtime = today;
    bedtime.tm_mday += nightOffset + (hours < 12); //midnight -> 3am is on next calendar day.
    bedtime.tm_hour = hours;
    bedtime.tm_min = mins;
    bedtime.tm_sec = 0;
    bedtime.tm_isdst = -1;

    const auto timestamp = std::mktime(&bedtime);
    return asp::SystemTime::fromUnix(timestamp);
}

asp::SystemTime Utils::GetNextBedtime() {
    const auto now = asp::SystemTime::now();
    const auto today = asp::localtime(now.to_time_t());

    const int nightOffset = today.tm_hour < 12? -1: 0;
    const auto firstBedtime = bedtimeForNight(today, nightOffset);

    if (firstBedtime > now)
        return firstBedtime;
    else
        return bedtimeForNight(today, nightOffset + 1);
}

asp::SystemTime Utils::MinutesFromPoint(const std::time_t point, const int minutes) {
    return asp::SystemTime::fromUnix(point + (minutes * 60));
}

asp::SystemTime Utils::MinutesFromNow(const int minutes) {
    return Utils::MinutesFromPoint(asp::SystemTime::now().to_time_t(), minutes);
}