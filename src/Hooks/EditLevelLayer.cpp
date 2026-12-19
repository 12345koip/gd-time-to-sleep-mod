#include <Geode/Geode.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"
#include "../Extra/Extra.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

class $modify(TTSEditLevelLayer, EditLevelLayer) {
    void onEdit(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            Extra::ShowLockoutNotification();
            return;
        }

        return EditLevelLayer::onEdit(sender);
    }

    void onPlay(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            Extra::ShowLockoutNotification();
            return;
        }

        return EditLevelLayer::onPlay(sender);
    }
};