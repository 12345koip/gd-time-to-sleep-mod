#include <Geode/Geode.hpp>
#include <Geode/modify/LevelPage.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"
#include "../Extra/Extra.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

class $modify(TTSLevelPage, LevelPage) {
    void onPlay(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            Extra::ShowLockoutNotification();
            return;
        }

        return LevelPage::onPlay(sender);
    }
};