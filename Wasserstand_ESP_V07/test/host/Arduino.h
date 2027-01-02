#pragma once
#include <cstdint>
#include <cstdlib>
#include <cmath>
#define F(s) s
int digitalRead(int pin);
#include <ctime>
#include <string>
#include <sys/types.h>

using byte = uint8_t;
using String = std::string;
unsigned long millis();
void digitalWrite(int pin, int value);
inline void configTzTime(const char*, const char*, const char*) {}
struct SilentSerial {
    template<class T> void print(T) {}
    template<class T> void println(T) {}
};
extern SilentSerial Serial;
#ifdef _WIN32
inline tm* localtime_r(const time_t* now, tm* out) {
    *out = *std::localtime(now);
    return out;
}
#endif
