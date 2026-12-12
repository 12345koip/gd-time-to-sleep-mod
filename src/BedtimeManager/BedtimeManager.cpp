#include "BedtimeManager.hpp"
#include "../Utils/Utils.hpp"
#include <arc/time/Sleep.hpp>

using namespace TimeToSleep;
using namespace geode::prelude;


BedtimeManager::BedtimeManager() {
    const auto bedtimeStr = Mod::get()->getSettingValue<std::string>("bedtime");
    const auto bedtimePoint = Utils::GetNextBedtime(bedtimeStr);

    if (bedtimePoint.isErr()) {
        log::error("could not load saved bedtime: \"{}\". Defaulting to now.", bedtimePoint.unwrapErr());
        geode::Notification::create("Could not load bedtime. Please reset it in the settings menu.", NotificationIcon::Error)->show();
        this->m_nextBedtime = asp::SystemTime::now();
    } else
        this->m_nextBedtime = bedtimePoint.unwrap();

    this->RecalculateBedtimeMonitor();

    geode::listenForSettingChanges<std::string>("bedtime", [this](const std::string& bedtimeStr) -> void {
        const auto bedtimeRes = Utils::GetNextBedtime(bedtimeStr);
        if (!bedtimeRes.ok()) {
            geode::Notification::create("Could not update bedtime setting. Please try again.", NotificationIcon::Error)->show();
            return;
        }

        this->m_nextBedtime = bedtimeRes.unwrap();
        this->RecalculateBedtimeMonitor();
        geode::Notification::create("Bedtime updated successfully.", NotificationIcon::Success)->show();
    });
}

void BedtimeManager::RecalculateBedtimeMonitor() {
    this->m_bedtimeActionTask.cancel();

    const auto timeLeftRes = this->m_nextBedtime - asp::SystemTime::now();
    if (!timeLeftRes) return;

    const auto minsLeft = timeLeftRes->minutes();
    this->m_timesNotifiedThisSession = (minsLeft < 30) + (minsLeft < 10) + (minsLeft < 5);
    int minutesBeforeBedtime = 0;

    switch (this->m_timesNotifiedThisSession) {
        case 0: minutesBeforeBedtime = 30; break;
        case 1: minutesBeforeBedtime = 10; break;
        case 2: minutesBeforeBedtime = 5; break;
        case 3: minutesBeforeBedtime = 0; break;
        default: return;
    }

    const auto nextNotificationAt = asp::SystemTime::fromUnix(
        this->m_nextBedtime.to_time_t() - (minutesBeforeBedtime * 60)
    );

    this->m_bedtimeActionTask.spawn(
        arc::sleep(nextNotificationAt.until()),
        [this]() -> void {this->OnBedtimeTimerEnded();}
    );
}

void BedtimeManager::OnBedtimeTimerEnded() {
    const char* notifStr = nullptr;
    asp::SystemTime nextNotificationAt;

    switch (this->m_timesNotifiedThisSession) {
        case 0: {
            notifStr = "30 minutes until bedtime.";
            nextNotificationAt = Utils::MinutesFromNow(20);
            break;
        }

        case 1: {
            notifStr = "10 minutes until bedtime.";
            nextNotificationAt = Utils::MinutesFromNow(5);
            break;
        }

        case 2: {
            notifStr = "5 minutes until bedtime. Finish up!";
            nextNotificationAt = Utils::MinutesFromNow(5);
            break;
        }

        case 3:
            notifStr = "Time for bed. This is your last attempt.";
            break;

        default:
            log::warn("[OnBedtimeTimerEnded]: secret 4th option. how on earth did you get here?");
    }

    if (!nextNotificationAt.isPast()) {
        this->m_bedtimeActionTask.spawn(
            arc::sleep(nextNotificationAt.until()),
            [this]() -> void {this->OnBedtimeTimerEnded();}
        );
    }

    geode::Notification::create(notifStr, NotificationIcon::Info)->show();
    ++this->m_timesNotifiedThisSession;
}
