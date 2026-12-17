#include <Geode/Geode.hpp>
#include "./BedtimeManager/BedtimeManager.hpp"

using namespace geode::prelude;

static void FirstTimePopupProcess() {
    if (!Mod::get()->setSavedValue("firstTime", true)) {
        FLAlertLayer::create(
            "Time to Sleep",

            "Looks like it's your first time using <cy>Time to Sleep</c>! To get started, open up"
            " the <cc>Geode</c> menu, go to <cy>Time to Sleep's settings</c>, and set the time you want to go to bed at.",

            "OK"
        )->show();
    }
}

$on_game(Loaded) {
    FirstTimePopupProcess();
    auto* manager = TimeToSleep::BedtimeManager::GetSingleton();

    geode::ButtonSettingPressedEventV3(Mod::get(), "force-reset-button").listen([manager](auto) -> void {
        if (!manager->PlayerIsLockedOut()) {
            geode::Notification::create("Lockout is not currently active!", NotificationIcon::Error)->show();
            return;
        }

        geode::createQuickPopup(
            "Are you sure?",
            "Do you really need to do this? Sleeping might be a better idea.",
            "Cancel", "Deprive",
            [manager](auto, bool didClickYes) -> void {
                if (!didClickYes) return;
                manager->ForceLiftLockoutRestriction();
                geode::Notification::create("Restriction lifted. Happy sleep deprivation! :)", NotificationIcon::Info)->show();
            }
        );
    }).leak();
}