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
            [this](auto, bool) -> void {
                if (auto* pauseLayer = static_cast<PauseLayer*>(this->getParent()->getChildByID("PauseLayer")))
                    pauseLayer->onQuit(this);
            }
        )->show();
    }
};