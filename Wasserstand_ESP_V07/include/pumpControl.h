/***********************************************************************************
 *
 * pumpControl.h
 *
 */

//*******************************************************************************

#ifndef PUMPCONTROL_H
#define PUMPCONTROL_H

#include <Arduino.h>
// #include <timeserver.h>

// variables and constants

struct PumpStatus
{
    int pump1_operationTime; // operating time for pump A in minutes
    int pump2_operationTime; // operating time for pump B in minutes
    int linkPump;            // logical connection
                             // 0:  1 <-> A  // 2 <-> B
                             // 1:  1 <-> B  // 2 <-> A
};

struct PumpControl
{
    int pump1_op; // indicator, that pump1 is running
    int pump2_op; // indicator, that pump2 is running

    int pumpA_op; // indicator, that pumpA is running
    int pumpB_op; // indicator, that pumpB is running

    int manualPumpControl;
    int manPump1Enabled;
    int manPump2Enabled;

    int checkPump1;
    int checkPump2;
};

//*******************************************************************************

unsigned long manualRemaining();
void manualCommand(int command);
void refreshManualControl(PumpControl &control);
void measureOperatingTime(PumpStatus &pumpStatus, PumpControl &pumpControl);
void controlPump(PumpControl &pumpControl);
void selectPump(PumpStatus &pumpStatus, PumpControl &pumpControl);
struct PumpOutputs {
    bool pump1;
    bool pump2;
    const char *mode;
};
const PumpOutputs &lastPumpOutputs();
void manualPumpOperation(const PumpControl &control);
void initTimeZone();
void checkDailyTrigger(PumpStatus &pumpStatus, PumpControl &pumpControl,
                       int &triggerCheckPump);
void checkPump(PumpStatus &pumpStatus, PumpControl &pumpControl, int triggerCheckPump,
               unsigned long dailyPumpRunTime);

#endif
