#include "BedtimeManager.hpp"
#include "../Utils/Utils.hpp"
#include "../Extra/Extra.hpp"
#include <arc/time/Sleep.hpp>

using namespace TimeToSleep;
using namespace geode::prelude;


BedtimeManager::BedtimeManager() {
    const auto savedBedtimePoint = Mod::get()->getSavedValue<std::time_t>("savedLockoutPoint", 0);
    const auto now = asp::SystemTime::now().to_time_t();

    if (Utils::MinutesFromPoint(savedBedtimePoint, 180).isFuture() && savedBedtimePoint <= now) {
        log::debug("lockout active!");
        this->m_nextBedtime = asp::SystemTime::fromUnix(savedBedtimePoint);
        this->LockPlayerOut(this->m_nextBedtime);
        this->m_notificationStep = 4;
        geode::Notification::create("It's time for bed. You won't be able to play any levels.", NotificationIcon::Info)->show();
    } else {
        log::debug("no lockout active.");
        this->m_playerIsLockedOut = false;
        this->RecalculateBedtimeMonitor();
    }

    //gotta recalculate on change
    geode::listenForSettingChanges<std::string>("bedtime", [this](const std::string& bedtimeStr) -> void {
        log::debug("bedtime changed to {}", bedtimeStr);
        this->RecalculateBedtimeMonitor();
        geode::Notification::create("Bedtime updated successfully.", NotificationIcon::Success)->show();
    });
}

void BedtimeManager::ForceLiftLockoutRestriction() {
    log::debug("force-lifting restrictions");
    this->m_playerIsLockedOut = false;
    this->m_notificationStep = 0;
    this->RecalculateBedtimeMonitor();
}

void BedtimeManager::ReloadBedtime() {
    log::debug("reloading bedtime");
    const auto bedtimeStr = Mod::get()->getSettingValue<std::string>("bedtime");
    const auto bedtimePointRes = Utils::GetNextBedtime(bedtimeStr);

    log::debug("bedtime str: {}", bedtimeStr);

    if (bedtimePointRes.isErr()) {
        log::error("could not load saved bedtime: \"{}\". Defaulting to now.", bedtimePointRes.unwrapErr());
        geode::Notification::create("Could not load bedtime. Please reset it in the settings menu.", NotificationIcon::Error)->show();
        this->m_nextBedtime = asp::SystemTime::now();
    } else {
        const auto bedtime = bedtimePointRes.unwrap();
        this->m_nextBedtime = bedtime;
        Mod::get()->setSavedValue<std::time_t>("savedLockoutPoint", bedtime.to_time_t());
    }
}

void BedtimeManager::RecalculateBedtimeMonitor() {
    log::debug("recalculating and reloading bedtime");
    this->m_bedtimeActionTask.cancel();
    if (this->m_playerIsLockedOut) return;

    this->ReloadBedtime();

    const auto timeLeftRes = this->m_nextBedtime - asp::SystemTime::now();
    if (!timeLeftRes) return;

    //gotta use seconds bc minutes truncates yayy
    const auto secsLeft = timeLeftRes->seconds();
    this->m_notificationStep = (secsLeft < 1800) + (secsLeft < 600) + (secsLeft < 300);
    log::debug("notification step: {}", this->m_notificationStep);

    int minutesBeforeBedtime = 0;
    switch (this->m_notificationStep) {
        case 0: minutesBeforeBedtime = 30; break;
        case 1: minutesBeforeBedtime = 10; break;
        case 2: minutesBeforeBedtime = 5; break;
        case 3: minutesBeforeBedtime = 0; break;
        default: return;
    }

    log::debug("reminder step: {} minutes before bedtime", minutesBeforeBedtime);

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

void BedtimeManager::LockPlayerOut(const asp::SystemTime lockoutTime) {
    this->m_playerIsLockedOut = true;
    Mod::get()->setSavedValue<std::time_t>("savedLockoutPoint", lockoutTime.to_time_t());
    Extra::EvictFromEditor();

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
