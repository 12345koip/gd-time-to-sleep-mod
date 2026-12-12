#include <Geode/Geode.hpp>

using namespace geode::prelude;

$on_game(Loaded) {
    geode::Notification::create("hi", NotificationIcon::Info)->show();
}