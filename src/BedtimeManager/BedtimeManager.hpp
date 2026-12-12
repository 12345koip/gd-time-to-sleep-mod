#pragma once
#include <Geode/Geode.hpp>

namespace TimeToSleep {
    class BedtimeManager final {
        private:
            uint8_t m_timesNotifiedThisSession = 0;
            asp::SystemTime m_nextBedtime;
            geode::async::TaskHolder<void> m_bedtimeActionTask;

            void OnBedtimeTimerEnded();

        public:
            BedtimeManager();

            void RecalculateBedtimeMonitor();

            static BedtimeManager* GetSingleton() {
                static BedtimeManager singleton;
                return &singleton;
            }
    };
}