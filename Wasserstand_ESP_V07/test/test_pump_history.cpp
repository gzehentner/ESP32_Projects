// Standalone: g++ -std=c++11 -Iinclude test/test_pump_history.cpp
#include "PumpHistory.h"
#include <cassert>

int main() {
    PumpHistory history;
    assert(history.size() == 0);
    const uint64_t start = 0xffffffffULL - 1000;
    history.record(start, false, false);
    history.record(start + 1, false, false);
    assert(history.size() == 1 && history.timeAt(0) == start);
    history.record(start + 2000, true, false);
    history.record(start + 7000, true, true);
    history.record(start + 7001, false, true);
    history.record(start + 8000, false, false);
    assert(history.size() == 5 && history.state(0) == 0);
    assert(history.state(1) == 1 && history.state(2) == 3);
    assert(history.state(3) == 2 && history.state(4) == 0);
    assert(history.timeAt(2) - history.timeAt(1) == 5000);
    for (unsigned i = 1; i <= 600; ++i) {
        history.record(start + 8000 + i, i & 1, i & 2);
    }
    assert(history.size() == PumpHistory::capacity);
    for (unsigned i = 0; i < history.size(); ++i) {
        const unsigned expected = 601 - history.size() + i;
        assert(history.state(i) == (expected & 3));
        assert(history.timeAt(i) == start + 8000 + expected);
    }
}
