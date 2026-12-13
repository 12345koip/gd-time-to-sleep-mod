#pragma once
#include <Geode/Geode.hpp>

namespace TimeToSleep {
    class BedtimeManager final {
        private:
            uint8_t m_notificationStep = 0;
            bool m_playerIsLockedOut = false;
            asp::SystemTime m_lockedOutAt;
            asp::SystemTime m_nextBedtime;
            geode::async::TaskHolder<void> m_bedtimeActionTask;
            geode::async::TaskHolder<void> m_unlockTask;

            void OnBedtimeTimerEnded();

        public:
            BedtimeManager();

            void RecalculateBedtimeMonitor();
            bool ShouldEvictPlayer() const;
            void LockPlayerOut();

            static BedtimeManager* GetSingleton() {
                static BedtimeManager singleton;
                return &singleton;
            }
    };
}