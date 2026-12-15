#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace geode::prelude;
using namespace TimeToSleep;

class $modify(TTSPlayLayer, PlayLayer) {
    void resetLevel() {
        auto* manager = BedtimeManager::GetSingleton();
        if (!manager->PlayerIsLockedOut()) return PlayLayer::resetLevel();

        PlayLayer::pauseGame(false);

        geode::createQuickPopup(
            "Bedtime",
            "It's time to go to bed. That's all for tonight.",
            "OK",
            nullptr,
            [this](auto, bool) -> void {
                auto* scene = this->getParent();
                if (!scene) return;

                if (auto* pauseLayer = static_cast<PauseLayer*>(scene->getChildByID("PauseLayer")))
                    pauseLayer->onQuit(this);
            }
        );
    }
};