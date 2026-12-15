#include <Geode/Geode.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

class $modify(TTSEditLevelLayer, EditLevelLayer) {
    void onEdit(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            geode::Notification::create("It's time for bed.", NotificationIcon::Error)->show();
            return;
        }

        return EditLevelLayer::onEdit(sender);
    }

    void onPlay(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            geode::Notification::create("It's time for bed.", NotificationIcon::Error)->show();
            return;
        }

        return EditLevelLayer::onPlay(sender);
    }
};