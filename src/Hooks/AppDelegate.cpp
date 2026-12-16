#include <Geode/Geode.hpp>
#include <Geode/modify/AppDelegate.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

class $modify(TTSAppDelegate, AppDelegate) {
    void applicationWillEnterForeground() {
        AppDelegate::applicationWillEnterForeground();
        BedtimeManager::GetSingleton()->OnApplicationUnsuspended();
    }
};