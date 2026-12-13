#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

class $modify(LevelInfoLayer) {
    static void onModify(auto& self) {
        if (!self.setHookPriority("LevelInfoLayer::onPlay", Priority::VeryEarly))
            log::warn("could not set LevelInfoLayer::onPlay hook priority");
    }

    void onPlay(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            geode::Notification::create("It's time for bed.", NotificationIcon::Error)->show();
            return;
        }

        return LevelInfoLayer::onPlay(sender);
    }
};