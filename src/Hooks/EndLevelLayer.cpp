#include <Geode/Geode.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace geode::prelude;
using namespace TimeToSleep;

class $modify(TTSEndLevelLayer, EndLevelLayer) {
    void onEdit(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            geode::Notification::create("It's time for bed.", NotificationIcon::Error)->show();
            return;
        }

        return EndLevelLayer::onEdit(sender);
    }

    void onReplay(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            geode::Notification::create("It's time for bed.", NotificationIcon::Error)->show();
            return;
        }

        return EndLevelLayer::onReplay(sender);
    }
};