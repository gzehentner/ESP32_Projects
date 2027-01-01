// Run test/run_pump_tests.ps1. Link the actual controller with fake hardware.
#include <waterlevel_defines.h>
#include <waterlevel.h>
#include <PumpHistory.h>
#include <cstdio>
#include <cstring>
#include <climits>

static_assert(ULONG_MAX == 0xffffffffUL, "Use a 32-bit unsigned long as on ESP32");
static_assert(GPout_pump1 == 32 && GPout_pump2 == 33, "Check pump wiring");
static_assert(opTimeToExchange == 20 && DAILY_PUMP_RUN_TIME == 5000, "Review thresholds");
constexpr unsigned long unit = isLiveSystem ? 60000UL : 1000UL;
constexpr unsigned long delayB = isLiveSystem ? 360000UL : 11000UL;
static_assert(timeUnit_opTime == unit, "Unexpected counter unit");

SilentSerial Serial;
String currentDate, formattedTime;
int alarmState;
static unsigned long clockMs;
static int pins[2], writes, savedLink, calls;
static const char* scenario;
unsigned long millis() { return clockMs; }
int64_t esp_timer_get_time() { return int64_t(clockMs) * 1000; }
void appendFile(const char*, const char*) {}
void putSetupIni(PumpStatus &status) { ++writes; savedLink = status.linkPump; }

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "%s, t=%lu, alarm=%d, line %d: %s (P1=%d P2=%d)\n", \
                 scenario, clockMs, alarmState, __LINE__, #expr, pins[0], pins[1]); \
    std::exit(1); } } while (0)

void digitalWrite(int pin, int value) {
    CHECK(pin == 32 || pin == 33);
    pins[pin-32] = value;
}

// Bit 0 = A or P1, bit 1 = B or P2. Check both pins and the diagnostics.
void output(const PumpControl &p, int expected, const char* mode="Automatik") {
    pins[0] = pins[1] = -1;
    manualPumpOperation(p);
    ++calls;
    CHECK(pins[0] == (expected & 1) && pins[1] == (expected >> 1));
    const auto &actual = lastPumpOutputs();
    CHECK(actual.pump1 == pins[0] && actual.pump2 == pins[1]);
    CHECK(std::strcmp(mode, actual.mode) == 0);
    CHECK(pumpHistory.state(pumpHistory.size()-1) == expected);
}

int mapped(int logical, int link) {
    return link ? ((logical & 1) << 1) | (logical >> 1) : logical;
}

struct Fixture {
    PumpStatus status;
    PumpControl p{};
    explicit Fixture(int link) : status{0,0,link} {}
    // Isolate controlPump and selectPump from changes to the runtime counters.
    void step(unsigned long t, int alarm, int expected) {
        clockMs = t;
        alarmState = alarm;
        controlPump(p);
        CHECK(p.pumpA_op == (expected & 1) && p.pumpB_op == (expected >> 1));
        selectPump(status, p);
        output(p, mapped(expected, status.linkPump));
    }
};

void boundaries(int link, unsigned long base) {
    Fixture f(link);
    scenario = "5 -> 4: keep only A, even after timeout";
    f.step(base, 3, 0);
    f.step(base+1, 5, 1);
    f.step(base+2, 4, 1);
    f.step(base+delayB, 4, 1);
    f.step(base+delayB+1, 5, 3);
    f.step(base+delayB+2, 4, 3);
    f.step(base+delayB+3, 3, 0);
    scenario = "timer reset and exact boundary";
    base += delayB+10;
    f.step(base, 2, 0);
    f.step(base+1, 5, 1);
    f.step(base+delayB-unit, 5, 1);
    f.step(base+delayB-1, 5, 1);
    f.step(base+delayB, 5, 3);
    f.step(base+delayB+1, 5, 3);
    f.step(base+delayB+2, 2, 0);
    scenario = "5 -> 6 -> 5 -> 4 -> 3";
    f.step(base+delayB+3, 5, 1);
    f.step(base+delayB+4, 6, 3);
    f.step(base+delayB+5, 5, 3);
    f.step(base+delayB+6, 4, 3);
    f.step(base+delayB+7, 3, 0);
}

void sequences() {
    // All five-step paths through 2..6, before and after the B timer.
    // Columns: 2, 3, 4, 5, 6. Rows: off, A, both.
    const int next[3][5] = {{0,0,0,1,3},{0,0,1,1,3},{0,0,3,3,3}};
    int paths = 0;
    for (int link : {0,1}) {
        boundaries(link, 0);
        boundaries(link, ULONG_MAX-500);
        for (auto interval : {1UL, delayB/2, delayB+1}) {
            for (int code=0; code<3125; ++code) {
                char label[100];
                std::snprintf(label,sizeof label,"path=%d link=%d interval=%lu",code,link,interval);
                scenario=label;
                Fixture f(link);
                f.step(0,3,0); // reset the static timer in the real controller
                unsigned long lastOff=0;
                int state=0, digits=code;
                for (int i=1;i<=5;++i) {
                    const int col=digits%5;
                    digits/=5;
                    unsigned long t=i*interval;
                    const bool due=state==1 && t-lastOff>=delayB;
                    state=(col==3 && due) ? 3 : next[state==3 ? 2 : state][col];
                    f.step(t,col+2,state);
                    CHECK(f.status.linkPump==link);
                    if (!state) lastOff=t;
                }
                ++paths;
            }
        }
    }
    std::printf("%d alarm paths passed\n",paths);
}

void selection() {
    scenario="selectPump: mapping, threshold and persistence request";
    for (int link : {0,1}) for (int diff : {-150,-21,-20,-19,0,10,19,20,21,150})
    for (int state=0;state<4;++state) {
        PumpStatus status{200+diff,200,link};
        PumpControl p{};
        p.pumpA_op=state&1; p.pumpB_op=state>>1;
        const int expected=diff>20 ? 1 : diff< -20 ? 0 : link;
        writes=0;
        for(int repeat=0;repeat<2;++repeat) {
            selectPump(status,p);
            CHECK(status.linkPump==expected);
            CHECK(writes==(link!=expected));
            if(writes) CHECK(savedLink==expected);
            output(p,mapped(state,expected));
        }
    }
}

void overrides() {
    scenario="Hand > Pumpentest > Automatik";
    for(int bits=0;bits<128;++bits) {
        PumpControl p{bits&1,bits>>1&1,0,0,bits>>2&1,bits>>3&1,bits>>4&1,bits>>5&1,bits>>6&1};
        if(bits&4) output(p,bits>>3&3,"Hand");
        else if(bits&96) output(p,bits>>5,"Pumpentest");
        else output(p,bits&3);
    }
    scenario="daily test including pause, normal, high alarm and manual";
    for(int mode=0;mode<3;++mode) {
        Fixture f(0);
        f.p.manualPumpControl=mode==2;
        f.p.manPump2Enabled=1;
        for(unsigned ms : {0U,5000U,5001U,10001U,10002U,15002U,15003U}) {
            clockMs=mode*20000UL+ms;
            alarmState=mode==1 ? 6 : 3;
            checkPump(f.status,f.p,ms==0,DAILY_PUMP_RUN_TIME);
            controlPump(f.p);
            selectPump(f.status,f.p);
            int test=ms<5001 ? 1 : (ms>=10002 && ms<15003 ? 2 : 0);
            if(mode==2) output(f.p,2,"Hand");
            else if(test) output(f.p,test,"Pumpentest");
            else output(f.p,mode==1 ? 3 : 0);
        }
    }
}

void checkActiveExchange() {
    scenario="5 -> 4 or 5 -> 5 with runtime accounting";
    for(int link : {0,1}) for(int lead : {0,19,20}) for(int target : {4,5}) {
        Fixture f(link);
        writes=0;
        if(link) f.status.pump2_operationTime=lead;
        else f.status.pump1_operationTime=lead;
        // First tick consumes the previous measurement interval with both outputs off.
        clockMs+=unit+1;
        const int levels[]={3,5,target};
        for(int i=0;i<3;++i) {
            alarmState=levels[i];
            controlPump(f.p);
            measureOperatingTime(f.status,f.p);
            selectPump(f.status,f.p);
            CHECK(f.p.pumpA_op==(i!=0) && f.p.pumpB_op==0);
            const bool exchanged=i==2 && lead==20;
            const int expectedLink=exchanged ? 1-link : link;
            CHECK(f.status.linkPump==expectedLink);
            CHECK(writes==int(exchanged));
            output(f.p,i==0 ? 0 : (1<<expectedLink));
            clockMs+=i==1 ? unit+1 : 1;
        }
    }

    // At level 4, A stays on and B stays off across multiple exchanges.
    scenario="continuous single-pump demand, equal initial counters";
    for(int link : {0,1}) {
        Fixture f(link);
        writes=0;
        clockMs+=unit+1;
        for(int tick=-1;tick<=105;++tick) {
            alarmState=tick<0 ? 3 : tick==0 ? 5 : 4;
            controlPump(f.p);
            measureOperatingTime(f.status,f.p);
            selectPump(f.status,f.p);
            const int changes=(tick>=21)+(tick>=63)+(tick>=105);
            const int expectedLink=link^(changes%2);
            CHECK(f.status.linkPump==expectedLink && writes==changes);
            CHECK(f.status.pump1_operationTime+f.status.pump2_operationTime==(tick<0 ? 0 : tick));
            CHECK(std::abs(f.status.pump1_operationTime-f.status.pump2_operationTime)<=21);
            output(f.p,tick<0 ? 0 : (1<<expectedLink));
            clockMs+=unit+1;
        }
    }
}

int main() {
    std::printf("Profile: %s\n",isLiveSystem ? "Live" : "Dev");
    sequences();
    selection();
    overrides();
    checkActiveExchange();
    std::printf("%d output checks passed\n",calls);
    return 0;
}
