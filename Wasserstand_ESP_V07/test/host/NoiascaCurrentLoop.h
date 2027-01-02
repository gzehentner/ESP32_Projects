#pragma once
struct CurrentLoopSensor {
    CurrentLoopSensor(int,int,int,int) {}
    void begin() {}
    int getValueUnfiltered() { return 0; }
    int getAdc() { return 0; }
};
