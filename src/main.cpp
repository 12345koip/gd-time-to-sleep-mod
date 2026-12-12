#include <Geode/Geode.hpp>
#include "./BedtimeManager/BedtimeManager.hpp"

using namespace geode::prelude;

$on_game(Loaded) {
    TimeToSleep::BedtimeManager::GetSingleton();
}