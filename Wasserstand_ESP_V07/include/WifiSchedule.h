#pragma once
#include <stdint.h>

// One action per loop. An outage is reported once, not on every retry.
class WifiSchedule {
public:
    enum class Action { None, Start, Offline, Retry, Online, Restored, Lost };

#if defined(isLiveSystem) && isLiveSystem == 0
    bool requestPause(uint32_t now) {
        if (state != State::Connected || pending) return false;
        pending = true;
        requestedAt = now;
        return true;
    }

    bool paused() const { return radioOff; }

    void resume() {
        pending = false;
        resumeRequested = radioOff;
    }
#endif

    Action poll(uint32_t now, bool connected) {
#if defined(isLiveSystem) && isLiveSystem == 0
        if (radioOff) {
            if (!resumeRequested && now - lastAttempt < 60000U) return Action::None;
            radioOff = resumeRequested = false;
            lastAttempt = now;
            return Action::Retry;
        }
        if (pending && !connected) pending = false;
        // Give the HTTP response time to leave before stopping the radio.
        if (pending && now - requestedAt >= 500U) {
            pending = false;
            radioOff = true;
            state = State::Offline;
            lastAttempt = now;
            return Action::Lost;
        }
#endif
        if (state == State::Idle) {
            state = State::Connecting;
            lastAttempt = now;
            return Action::Start;
        }
        if (connected) {
            if (state == State::Connected) return Action::None;
            const bool restored = state == State::Offline;
            state = State::Connected;
            return restored ? Action::Restored : Action::Online;
        }
        if (state == State::Connected) {
            state = State::Offline;
            lastAttempt = now;
            return Action::Lost;
        }
        if (state == State::Connecting && now - lastAttempt >= 10000U) {
            state = State::Offline;
            return Action::Offline;
        }
        if (now - lastAttempt >= 30000U) {
            lastAttempt = now;
            return Action::Retry;
        }
        return Action::None;
    }

private:
#if defined(isLiveSystem) && isLiveSystem == 0
    uint32_t requestedAt = 0;
    bool pending = false, radioOff = false, resumeRequested = false;
#endif
    enum class State { Idle, Connecting, Connected, Offline };
    State state = State::Idle;
    uint32_t lastAttempt = 0;
};
