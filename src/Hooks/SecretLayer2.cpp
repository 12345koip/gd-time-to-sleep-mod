#include <Geode/Geode.hpp>
#include <Geode/modify/SecretLayer2.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"
#include "../Extra/Extra.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

class $modify(TTSSecretLayer2, SecretLayer2) {
    void onSecretLevel(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            Extra::ShowLockoutNotification();
            return;
        }

        return SecretLayer2::onSecretLevel(sender);
    }
};