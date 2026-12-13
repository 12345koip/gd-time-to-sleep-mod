#include "BedtimeManager.hpp"
#include "../Utils/Utils.hpp"
#include <arc/time/Sleep.hpp>

using namespace TimeToSleep;
using namespace geode::prelude;


BedtimeManager::BedtimeManager() {
    //load bedtime and setup task
    const auto bedtimeStr = Mod::get()->getSettingValue<std::string>("bedtime");
    const auto bedtimePointRes = Utils::GetNextBedtime(bedtimeStr);

    if (bedtimePointRes.isErr()) {
        log::error("could not load saved bedtime: \"{}\". Defaulting to now.", bedtimePointRes.unwrapErr());
        geode::Notification::create("Could not load bedtime. Please reset it in the settings menu.", NotificationIcon::Error)->show();
        this->m_nextBedtime = asp::SystemTime::now();
    } else
        this->m_nextBedtime = bedtimePointRes.unwrap();

    this->RecalculateBedtimeMonitor();

    //and schedule the unlock (if it is locked)
    const auto lockedOutAt = Mod::get()->getSavedValue<std::time_t>("lastResetAt", asp::SystemTime().to_time_t());
    this->m_lockedOutAt = asp::SystemTime::fromUnix(lockedOutAt);
    const auto unlockTime = Utils::MinutesFromPoint(lockedOutAt, 180);

    if (unlockTime.isFuture()) {
        this->m_playerIsLockedOut = true;
        this->m_unlockTask.spawn(
            arc::sleep(unlockTime.until()),
            [this]() -> void {
                this->m_playerIsLockedOut = false;
                geode::Notification::create("Bedtime expired. Levels unlocked!", NotificationIcon::Success)->show();
                this->RecalculateBedtimeMonitor();
            }
        );
    } else
        this->m_playerIsLockedOut = false;


    //gotta recalculate on change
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
    this->m_notificationStep = (minsLeft < 30) + (minsLeft < 10) + (minsLeft < 5);
    int minutesBeforeBedtime = 0;

    switch (this->m_notificationStep) {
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

    switch (this->m_notificationStep) {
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
    ++this->m_notificationStep;
}

bool BedtimeManager::ShouldEvictPlayer() const {
    return this->m_notificationStep == 3;
}

void BedtimeManager::LockPlayerOut() {
    this->m_playerIsLockedOut = true;
    Mod::get()->setSavedValue<std::time_t>("lastResetAt", asp::SystemTime::now().to_time_t());

    const auto unlockTime = Utils::MinutesFromNow(180);
    this->m_unlockTask.spawn(
        arc::sleep(unlockTime.until()),
        [this]() -> void {
            this->m_playerIsLockedOut = false;
            geode::Notification::create("Bedtime expired. Levels unlocked!", NotificationIcon::Success)->show();
            this->RecalculateBedtimeMonitor();
        }
    );
}
