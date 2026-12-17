#include <Geode/Geode.hpp>
#include <Geode/modify/AppDelegate.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

//stops the lazy initialisation of bedtime manager
//if the window is tabbed onto whilst the game is still loading
//(which would be when textures, etc. are still loading so ugly useless notif)
//this is basically guaranteed on mac.
static bool g_gameLoaded = false;

class $modify(TTSAppDelegate, AppDelegate) {
    void applicationWillEnterForeground() {
        AppDelegate::applicationWillEnterForeground();

        if (g_gameLoaded)
            BedtimeManager::GetSingleton()->OnApplicationUnsuspended();
    }
};

$on_game(Loaded) {
    g_gameLoaded = true;
}