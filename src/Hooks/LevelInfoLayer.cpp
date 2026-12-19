#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"
#include "../Extra/Extra.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

class $modify(LevelInfoLayer) {
    void onPlay(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            Extra::ShowLockoutNotification();
            return;
        }

        return LevelInfoLayer::onPlay(sender);
    }
};