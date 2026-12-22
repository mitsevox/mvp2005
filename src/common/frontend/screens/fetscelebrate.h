// fetscelebrate.h: TSCELEBRATE, the clubs and the date over a film. The factory builds it for
// that name (0x800BCF98), which gives the class its name. The name is that of the film, and the
// factory knows it for a second, smaller class as well.
#ifndef FETSCELEBRATE_H
#define FETSCELEBRATE_H

#include "common/frontend/fescreen.h"

class cFEScreenAnim;

// Fills in the logos and names of the user's clubs and today's date wherever the layout has an
// element named for them, and goes on when its film is over.
class cFETSCelebrate : public cFEMenuScreen {
public:
    cFETSCelebrate(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFETSCelebrate() {}

    virtual void Init();
    virtual void Update();

private:
    void ShowTeams();
    void FillElement(cFEElement* element);

    cFEScreenAnim* mMovie;
    unsigned int mOrganization; // the user's
    unsigned int mAwayTeam;     // of the next game; never set
    unsigned int mHomeTeam;     // the same
};

#endif
