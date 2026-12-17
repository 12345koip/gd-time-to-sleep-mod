#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

class $modify(LevelInfoLayer) {
    void onPlay(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            geode::Notification::create("It's time for bed.", NotificationIcon::Error)->show();
            return;
        }

        return LevelInfoLayer::onPlay(sender);
    }
};