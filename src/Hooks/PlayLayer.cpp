#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "../BedtimeManager/BedtimeManager.hpp"

using namespace geode::prelude;
using namespace TimeToSleep;

class $modify(TTSPlayLayer, PlayLayer) {
    static void onModify(auto& self) {
        if (!self.setHookPriorityBeforePre("PlayLayer::resetLevel", "kx_.auto-pause-on-death"))
            log::warn("could not set hook priority for PlayLayer::resetLevel");
    }

    void resetLevel() {
        auto* manager = BedtimeManager::GetSingleton();
        if (!manager->PlayerIsLockedOut()) return PlayLayer::resetLevel();
        const auto doReferenceText = Mod::get()->getSettingValue<bool>("reference-text");

        PlayLayer::pauseGame(false);

        geode::createQuickPopup(
            "Bedtime",
            doReferenceText? "Aren't you forgetting something important?": "It's time to go to bed. That's all for tonight.",
            "OK",
            nullptr,
            [this](auto, bool) -> void {
                auto* scene = this->getParent();
                if (!scene) return;

                //just because i want the few extra bits pause layer's onQuit has
                if (auto* pauseLayer = static_cast<PauseLayer*>(scene->getChildByID("PauseLayer")))
                    pauseLayer->onQuit(this);
                else
                    PlayLayer::onQuit();
            }
        );
    }
};