#pragma once
#include <Geode/Geode.hpp>

namespace TimeToSleep {
    class BedtimeManager final {
        private:
            uint8_t m_notificationStep = 0;
            bool m_playerIsLockedOut;
            asp::SystemTime m_nextBedtime;
            geode::async::TaskHolder<void> m_bedtimeActionTask;
            geode::async::TaskHolder<void> m_unlockTask;

            void OnBedtimeTimerEnded();
            BedtimeManager();

        public:

            void ReloadBedtime();
            void RecalculateBedtimeMonitor();
            void ForceLiftLockoutRestriction();
            void LockPlayerOut(const asp::SystemTime lockoutTime = asp::SystemTime::now());
            bool PlayerIsLockedOut() const {return this->m_playerIsLockedOut;};
            void OnApplicationUnsuspended();

            static BedtimeManager* GetSingleton() {
                static BedtimeManager singleton;
                return &singleton;
            }
    };
}