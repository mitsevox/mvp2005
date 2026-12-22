// femeter.h: a bar on a menu screen that fills up. The names are ours (evidence.tsv).
#ifndef FEMETER_H
#define FEMETER_H

class cFEElement;
class cFEGroup;

// A group is a meter when it has a "METERBAR". The value goes from 0 to 1.
bool IsMeter(cFEGroup* group);                    // 0x800DC4BC
void SetMeterValue(cFEGroup* group, float value); // 0x800DC580
float GetMeterValue(cFEGroup* group);             // 0x800DC77C
// The same for the bar itself, which is so wide when it is full.
void SetMeterBarValue(cFEElement* bar, float width, float value); // 0x800DC50C
// The same for an upright bar.
void SetMeterBarHeight(cFEElement* bar, float height, float value); // 0x800DC728

#endif
