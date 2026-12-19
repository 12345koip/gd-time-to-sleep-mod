#include "BedtimeManager.hpp"
#include "../Utils/Utils.hpp"
#include "../Extra/Extra.hpp"
#include <arc/time/Sleep.hpp>

using namespace TimeToSleep;
using namespace geode::prelude;

//indexed by m_notificationStep, pair of {minutes before bedtime: notification text}
constexpr std::array<std::pair<int, const char*>, 4> kNotificationInfo {
    std::make_pair<int, const char*>(30, ""),
    {10, "10 minutes until bedtime."},
    {5, "5 minutes until bedtime. Finish up!"},
    {0, "Time for bed."}
};


BedtimeManager::BedtimeManager() {
    const auto doReferenceText = Mod::get()->getSettingValue<bool>("reference-text");
    const auto savedBedtimePoint = Mod::get()->getSavedValue<std::time_t>("savedLockoutPoint", 0);
    const auto now = asp::SystemTime::now().to_time_t();

    if (Utils::MinutesFromPoint(savedBedtimePoint, 180).isFuture() && savedBedtimePoint <= now) {
        log::debug("lockout active!");
        this->m_nextBedtime = asp::SystemTime::fromUnix(savedBedtimePoint);
        this->LockPlayerOut(this->m_nextBedtime);
        this->m_notificationStep = 4;
        geode::Notification::create(
            doReferenceText? "Aren't you forgetting something important?": "It's time for bed. You won't be able to play any levels.",
            NotificationIcon::Info
        )->show();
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

    const auto minutesBeforeBedtime = kNotificationInfo[this->m_notificationStep].first;
    log::debug("reminder step: {} minutes before bedtime", minutesBeforeBedtime);

    const auto nextNotificationAt = Utils::MinutesFromPoint(this->m_nextBedtime.to_time_t(), -minutesBeforeBedtime);
    this->m_bedtimeActionTask.spawn(
        arc::sleep(nextNotificationAt.until()),
        [this]() -> void {this->OnBedtimeTimerEnded();}
    );
}

void BedtimeManager::OnApplicationUnsuspended() {
    log::debug("application unsuspended! refreshing bedtime monitor.");

    const auto oldBedtime = this->m_nextBedtime;
    this->RecalculateBedtimeMonitor();
    const auto newBedtime = this->m_nextBedtime;

    if (newBedtime != oldBedtime) //bedtime passed whilst application was tabbed out.
        this->LockPlayerOut();
}

void BedtimeManager::OnBedtimeTimerEnded() {
    if (this->m_notificationStep >= kNotificationInfo.size()) {
        log::warn("[OnBedtimeTimerEnded] unexpected notification step {} (expected 0 to 3)", this->m_notificationStep);
        return;
    }

    const auto [minsBeforeBedtime, message] = kNotificationInfo[this->m_notificationStep];
    if (minsBeforeBedtime == 0)
        this->LockPlayerOut(this->m_nextBedtime);

    if (this->m_notificationStep + 1 < kNotificationInfo.size()) { //i.e. this isn't the last notification before bed
        const auto nextNotifTime = Utils::MinutesFromPoint(
            this->m_nextBedtime.to_time_t(),
            -(kNotificationInfo[this->m_notificationStep + 1].first)
        );

        if (nextNotifTime.isFuture())
            this->m_bedtimeActionTask.spawn(
                arc::sleep(nextNotifTime.until()),
                [this]() -> void {this->OnBedtimeTimerEnded();}
            );
    }

    geode::Notification::create(message, NotificationIcon::Info)->show();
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
