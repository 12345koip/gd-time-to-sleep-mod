#include <Geode/Geode.hpp>
#include "./BedtimeManager/BedtimeManager.hpp"

using namespace geode::prelude;

$on_game(Loaded) {
    auto* manager = TimeToSleep::BedtimeManager::GetSingleton();

    ButtonSettingPressedEventV3(Mod::get(), "force-reset-button").listen([manager](auto) -> void {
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