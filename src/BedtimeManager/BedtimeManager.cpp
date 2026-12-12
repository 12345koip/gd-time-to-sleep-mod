#include "BedtimeManager.hpp"
#include "../Utils/Utils.hpp"
#include "arc/time/Sleep.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;


BedtimeManager::BedtimeManager() {
    geode::listenForSettingChanges<std::string>("bedtime", [this](const std::string& bedtimeStr) -> void {
        const auto bedtimeRes = Utils::GetNextBedtime(bedtimeStr);
        if (!bedtimeRes.ok()) {
            geode::Notification::create("Could not update bedtime setting. Please try again.", NotificationIcon::Error)->show();
            return;
        }

        this->m_nextBedtime = bedtimeRes.unwrap();
        geode::Notification::create("Bedtime updated successfully.", NotificationIcon::Success)->show();
    });
}

void BedtimeManager::RecalculateBedtimeMonitor() {
    this->m_bedtimeActionTask.cancel();

    const auto timeLeftRes = this->m_nextBedtime - asp::SystemTime::now();
    if (!timeLeftRes) return;
    const auto minsLeft = timeLeftRes->minutes();

    this->m_timesNotifiedThisSession = 0 + (minsLeft < 30) + (minsLeft < 10) + (minsLeft < 5);
    this->m_bedtimeActionTask.spawn(
        arc::sleep(this->m_nextBedtime.until()),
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
        }

        case 1:
            notifStr = "10 minutes until bedtime.";
            nextNotificationAt = Utils::MinutesFromNow(5);

        case 2:
            notifStr = "5 minutes until bedtime. Finish up!";
            nextNotificationAt = Utils::MinutesFromNow(5);

        default:
            log::warn("[OnBedtimeTimerEnded]: secret 4th option. how on earth did you get here?");
    }

    if (!notifStr) return;
    this->m_bedtimeActionTask.spawn(
        arc::sleep(nextNotificationAt.until()),
        [this]() -> void {this->OnBedtimeTimerEnded();}
    );
}
