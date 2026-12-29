#pragma once
#include <stdint.h>

// Keep transitions independently of the much slower water-level filter.
class PumpHistory {
public:
    static constexpr unsigned capacity = 256;
    void record(uint64_t ms, bool pump1, bool pump2) {
        const uint8_t mask = pump1 | (pump2 << 1);
        if (count && state(count - 1) == mask) return;
        times[next] = ms;
        masks[next] = mask;
        next = (next + 1) % capacity;
        if (count < capacity) ++count;
    }

    unsigned size() const { return count; }
    uint64_t timeAt(unsigned i) const { return times[index(i)]; }
    uint8_t state(unsigned i) const { return masks[index(i)]; }

private:
    unsigned index(unsigned i) const { return (next + capacity - count + i) % capacity; }
    unsigned next = 0, count = 0;
    uint64_t times[capacity];
    uint8_t masks[capacity];
};

extern PumpHistory pumpHistory;
