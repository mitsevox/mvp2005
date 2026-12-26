// The file path is anchored by the random draw in Choose. Retail's class name is cRandomLoaded.
#ifndef RANDOMLOADEDCHOOSER_H
#define RANDOMLOADEDCHOOSER_H

#include "common/animation/randomchooser.h"

// Picks from the weighted animations available in the loaded animation data.
class cRandomLoaded : public cChooser {
public:
    cRandomLoaded();
    virtual ~cRandomLoaded();
    virtual void Register();

    // This chooser has no separate answer for the retry query.
    virtual int UpdateChoice(cChoice*, cChooseContext*) { return 0; }
    // This chooser has no selection for the event query.
    virtual int ChooseForEvent(cChoice*, cChooseContext*, int) { return 0; }

    // Look up the tuning record by its class name.
    virtual const char* GetName() { return sName; }
    // Identifies this tuning record to the chooser registry.
    virtual unsigned int GetTypeId() { return sTypeId; }

    virtual cTunables* Create();

    // Only available entries participate in the weighted draw.
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // Tuning name and its hash, owned by the original animation unit's data.
    static const char* sName;
    static unsigned int sTypeId;

private:
    cAssetWeightList mWeights; // 0x04: registered as "weights"
};

#endif
