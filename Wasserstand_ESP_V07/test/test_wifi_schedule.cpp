// Standalone host test: g++ -std=c++11 -Iinclude test/test_wifi_schedule.cpp
#ifndef isLiveSystem
#define isLiveSystem 0
#endif
#include "WifiSchedule.h"
#include <cassert>
#include <initializer_list>

int main() {
    using Action = WifiSchedule::Action;
    for (uint32_t start : {0U, 0xfffff000U}) {
        WifiSchedule wifi;
        assert(wifi.poll(start, false) == Action::Start);
        for (uint32_t ms = 1; ms <= 90001; ++ms) {
            const auto expected = ms == 10000 ? Action::Offline :
                ms % 30000 == 0 ? Action::Retry : Action::None;
            assert(wifi.poll(start + ms, false) == expected);
        }
        assert(wifi.poll(start + 91000, true) == Action::Restored);
        assert(wifi.poll(start + 92000, true) == Action::None);
        assert(wifi.poll(start + 93000, false) == Action::Lost);
        assert(wifi.poll(start + 122999, false) == Action::None);
        assert(wifi.poll(start + 123000, false) == Action::Retry);
        assert(wifi.poll(start + 124000, true) == Action::Restored);
#if isLiveSystem == 0
        WifiSchedule test;
        assert(!test.requestPause(start));
        assert(test.poll(start, false) == Action::Start);
        assert(test.poll(start + 10, true) == Action::Online);
        assert(test.requestPause(start + 20));
        assert(!test.requestPause(start + 21));
        assert(test.poll(start + 519, true) == Action::None);
        assert(test.poll(start + 520, true) == Action::Lost && test.paused());
        assert(test.poll(start + 30520, false) == Action::None);
        assert(test.poll(start + 60519, false) == Action::None);
        assert(test.poll(start + 60520, false) == Action::Retry && !test.paused());
        assert(test.poll(start + 90520, false) == Action::Retry);
        assert(test.poll(start + 90521, true) == Action::Restored);
        assert(test.requestPause(start + 91000));
        assert(test.poll(start + 91500, true) == Action::Lost);
        test.resume();
        assert(test.poll(start + 91501, false) == Action::Retry);
        assert(test.poll(start + 92000, true) == Action::Restored);
        assert(test.requestPause(start + 93000));
        test.resume();
        assert(test.poll(start + 94000, true) == Action::None && !test.paused());
        assert(test.requestPause(start + 95000));
        assert(test.poll(start + 95001, false) == Action::Lost && !test.paused());
        assert(test.poll(start + 96000, true) == Action::Restored);
        assert(test.poll(start + 97000, true) == Action::None);
#endif
    }

    WifiSchedule normal;
    assert(normal.poll(0, false) == Action::Start);
    assert(normal.poll(500, true) == Action::Online);
    assert(normal.poll(60000, true) == Action::None);
}
