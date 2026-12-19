#include <Geode/Geode.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"
#include "../Extra/Extra.hpp"

using namespace geode::prelude;
using namespace TimeToSleep;

class $modify(TTSEndLevelLayer, EndLevelLayer) {
    void onEdit(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            Extra::ShowLockoutNotification();
            return;
        }

        return EndLevelLayer::onEdit(sender);
    }

    void onReplay(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            Extra::ShowLockoutNotification();
            return;
        }

        return EndLevelLayer::onReplay(sender);
    }
};