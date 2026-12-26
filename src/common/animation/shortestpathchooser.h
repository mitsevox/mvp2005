// Retail names cShortestPathChooser through its tuning registration. The file path is provisional.
#ifndef SHORTESTPATHCHOOSER_H
#define SHORTESTPATHCHOOSER_H

#include "common/animation/chooser.h"

// Leaves the animation choice to the common chooser chain.
class cShortestPathChooser : public cChooser {
public:
    cShortestPathChooser();

    // The chooser has no resources of its own.
    virtual ~cShortestPathChooser() {}
    virtual void Register();

    // This chooser has no separate answer for the retry query.
    virtual int ChooserSlot13(cChoice*, cChooseContext*) { return 0; }
    // This chooser has no selection for the event query.
    virtual int ChooserSlot12(cChoice*, cChooseContext*, int) { return 0; }

    // Look up the tuning record by its class name.
    virtual const char* GetName() { return sName; }
    // Identifies this tuning record to the chooser registry.
    virtual unsigned int GetTypeId() { return sTypeId; }

    virtual cTunables* Create();

    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // Tuning name and its hash, owned by the original animation unit's data.
    static const char* sName;
    static unsigned int sTypeId;
};

#endif
