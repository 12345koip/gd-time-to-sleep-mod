#include <Geode/Geode.hpp>
#include <Geode/modify/SecretLayer2.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

class $modify(TimeToSleepSecretLayer2, SecretLayer2) {
    static void onModify(auto& self) {
        if (!self.setHookPriority("SecretLayer2::onSecretLevel", Priority::VeryEarly))
            log::warn("could not set SecretLayer2::onSecretLevel hook priority");
    }

    void onSecretLevel(CCObject* sender) {
        if (BedtimeManager::GetSingleton()->PlayerIsLockedOut()) {
            geode::Notification::create("It's time for bed.", NotificationIcon::Error)->show();
            return;
        }

        return SecretLayer2::onSecretLevel(sender);
    }
};