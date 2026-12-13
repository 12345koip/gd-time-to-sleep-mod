#include <Geode/Geode.hpp>
#include <Geode/modify/LevelPage.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

class $modify(TimeToSleepLevelPage, LevelPage) {
    static void onModify(auto& self) {
        if (!self.setHookPriority("LevelPage::onPlay", Priority::VeryEarly))
            log::warn("could not set LevelPage::onPlay hook priority");
    }

    void onPlay(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            geode::Notification::create("It's time for bed.", NotificationIcon::Error)->show();
            return;
        }

        return LevelPage::onPlay(sender);
    }
};