#include "BedtimeManager.hpp"
#include "../Utils/Utils.hpp"
#include <arc/time/Sleep.hpp>

using namespace TimeToSleep;
using namespace geode::prelude;


BedtimeManager::BedtimeManager() {
    const auto lastBedtime = Mod::get()->getSavedValue<std::time_t>("nextBedtime", 0);
    const auto lockedOutAt = Mod::get()->getSavedValue<std::time_t>("lockedOutAt", 0);

    this->RecalculateBedtimeMonitor();

    const auto now = asp::SystemTime::now().to_time_t();
    const auto lockoutStart = asp::SystemTime::fromUnix(std::max(lockedOutAt, lastBedtime));

    if (Utils::MinutesFromPoint(lockoutStart.to_time_t(), 180).isFuture() && lockoutStart.to_time_t() <= now) {
        this->LockPlayerOut(lockoutStart);
        this->m_notificationStep = 4;
        this->m_bedtimeActionTask.cancel();
    } else
        this->m_playerIsLockedOut = false;

    //gotta recalculate on change
    geode::listenForSettingChanges<std::string>("bedtime", [this](const std::string& bedtimeStr) -> void {
        this->RecalculateBedtimeMonitor();
        geode::Notification::create("Bedtime updated successfully.", NotificationIcon::Success)->show();
    });
}


void BedtimeManager::ReloadBedtime() {
    const auto bedtimeStr = Mod::get()->getSettingValue<std::string>("bedtime");
    const auto bedtimePointRes = Utils::GetNextBedtime(bedtimeStr);

    if (bedtimePointRes.isErr()) {
        log::error("could not load saved bedtime: \"{}\". Defaulting to now.", bedtimePointRes.unwrapErr());
        geode::Notification::create("Could not load bedtime. Please reset it in the settings menu.", NotificationIcon::Error)->show();
        this->m_nextBedtime = asp::SystemTime::now();
    } else {
        const auto bedtime = bedtimePointRes.unwrap();
        this->m_nextBedtime = bedtime;
        Mod::get()->setSavedValue<std::time_t>("nextBedtime", bedtime.to_time_t());
    }
}

void BedtimeManager::RecalculateBedtimeMonitor() {
    this->m_bedtimeActionTask.cancel();
    this->ReloadBedtime();

    const auto timeLeftRes = this->m_nextBedtime - asp::SystemTime::now();
    if (!timeLeftRes) return;

    const auto minsLeft = timeLeftRes->minutes();
    this->m_notificationStep = 0 + (minsLeft <= 30) + (minsLeft <= 10) + (minsLeft <= 5);

    int minutesBeforeBedtime = 0;
    switch (this->m_notificationStep) {
        case 0: minutesBeforeBedtime = 30; break;
        case 1: minutesBeforeBedtime = 10; break;
        case 2: minutesBeforeBedtime = 5; break;
        case 3: minutesBeforeBedtime = 0; break;
        default: return;
    }

    const auto nextNotificationAt = Utils::MinutesFromPoint(this->m_nextBedtime.to_time_t(), -minutesBeforeBedtime);
    this->m_bedtimeActionTask.spawn(
        arc::sleep(nextNotificationAt.until()),
        [this]() -> void {this->OnBedtimeTimerEnded();}
    );
}

void BedtimeManager::OnBedtimeTimerEnded() {
    const char* notifStr = nullptr;
    asp::SystemTime nextNotificationAt;

    switch (this->m_notificationStep) {
        case 0: { //first notification, 30 min reminder
            notifStr = "30 minutes until bedtime.";
            nextNotificationAt = Utils::MinutesFromPoint(this->m_nextBedtime.to_time_t(), -10);
            break;
        }

        case 1: { //second notification, 10 min reminder
            notifStr = "10 minutes until bedtime.";
            nextNotificationAt = Utils::MinutesFromPoint(this->m_nextBedtime.to_time_t(), -5);
            break;
        }

        case 2: { //third notification, 5 min reminder
            notifStr = "5 minutes until bedtime. Finish up!";
            nextNotificationAt = this->m_nextBedtime;
            break;
        }

        case 3: {
            notifStr = "Time for bed.";
            this->LockPlayerOut(this->m_nextBedtime);

            break;
        }

        default:
            log::warn("[OnBedtimeTimerEnded]: unexpected notification step {}", this->m_notificationStep);
            return;
    }

    if (nextNotificationAt.isFuture()) { //not at bedtime yet.
        this->m_bedtimeActionTask.spawn(
            arc::sleep(nextNotificationAt.until()),
            [this]() -> void {this->OnBedtimeTimerEnded();}
        );
    }

    geode::Notification::create(notifStr, NotificationIcon::Info)->show();
    ++this->m_notificationStep;
}

bool BedtimeManager::ShouldEvictPlayer() const {
    return this->m_notificationStep >= 3;
}

void BedtimeManager::LockPlayerOut(const asp::SystemTime lockoutTime) {
    this->m_playerIsLockedOut = true;
    this->m_lockedOutAt = lockoutTime;
    Mod::get()->setSavedValue<std::time_t>("lastLockoutAt", lockoutTime.to_time_t());

    const auto unlockTime = Utils::MinutesFromPoint(lockoutTime.to_time_t(), 180);
    this->m_unlockTask.spawn(
        arc::sleep(unlockTime.until()),
        [this]() -> void {
            this->m_playerIsLockedOut = false;
            this->m_notificationStep = 0;
            geode::Notification::create("Bedtime expired. Levels unlocked!", NotificationIcon::Success)->show();
            this->RecalculateBedtimeMonitor();
        }
    );
}
