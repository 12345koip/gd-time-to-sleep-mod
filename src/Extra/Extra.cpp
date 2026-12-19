#include <Geode/Geode.hpp>
#include "Extra.hpp"

using namespace TimeToSleep;
using namespace geode::prelude;

void Extra::EvictFromEditor() {
    log::debug("evicting player from editor");
    auto* editorLayer = LevelEditorLayer::get();
    if (!editorLayer || !editorLayer->m_editorUI) return;

    editorLayer->m_editorUI->onPause(nullptr);

    auto* scene = editorLayer->getParent();
    if (!scene) return;

    auto* pauseLayer = static_cast<EditorPauseLayer*>(scene->getChildByID("EditorPauseLayer"));
    if (!pauseLayer) return;

    geode::createQuickPopup(
        "Bedtime",
        "It's time to go to bed. That's all for tonight.",
        "OK", nullptr,
        [pauseLayer](auto, bool) -> void {
            if (!pauseLayer) return;

            log::debug("post-popup eviction");
            pauseLayer->onSaveAndExit(nullptr);
        }
    );
}

void Extra::ShowLockoutNotification() {
    const auto doReferenceText = Mod::get()->getSettingValue<bool>("reference-text");
    geode::Notification::create(
        doReferenceText? "Aren't you forgetting something important?": "It's time for bed.",
        NotificationIcon::Error
    )->show();
}