// Retail names cFitnessChooser through its tuning registration. The file path is provisional.
#ifndef FITNESSCHOOSER_H
#define FITNESSCHOOSER_H

#include "common/animation/chooser.h"

// The list registered as "animlist". In progress: the original class name and entry layout
// are unresolved. This declaration models the vtable used by the chooser's destruction.
class cFitnessAnimList : public cParsable {
public:
    virtual void Parse(const char* text, int size);
    virtual ~cFitnessAnimList();
};

// Selects animations using the catch or tag fitness settings. In progress: only the prefix
// needed for destruction is modeled here. The retail allocation is 0x34 bytes.
class cFitnessChooser : public cChooser {
public:
    cFitnessChooser();
    virtual ~cFitnessChooser();
    virtual void Register();

    // Look up the tuning record by its class name.
    virtual const char* GetName() { return sName; }
    // Identifies this tuning record to the chooser registry.
    virtual unsigned int GetTypeId() { return 0x293E00F7; }

    virtual cTunables* Create();

    // This chooser has no selection for the event query.
    virtual int ChooserSlot12(cChoice*, cChooseContext*, int) { return 0; }
    // This chooser has no separate answer for the retry query.
    virtual int ChooserSlot13(cChoice*, cChooseContext*) { return 0; }
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // The tuning name shares the original animation unit's data.
    static const char* sName;

private:
    cFitnessAnimList mAnimations; // 0x04: registered as "animlist"
};

#endif
