#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace geode::prelude;
using namespace TimeToSleep;

class $modify(TimeToSleepPlayLayer, PlayLayer) {
    void resetLevel() {
        auto* manager = BedtimeManager::GetSingleton();
        if (!manager->ShouldEvictPlayer()) return PlayLayer::resetLevel();

        PlayLayer::pauseGame(false);
        geode::createQuickPopup(
            "Bedtime",
            "It's time to go to bed. That's all for tonight.",
            "OK",
            nullptr,
            [this, manager](auto, bool) -> void {
                PlayLayer::onExit();
                manager->LockPlayerOut();
            }
        )->show();
    }
};