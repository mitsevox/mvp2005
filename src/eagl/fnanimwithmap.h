#ifndef EAGL_FNANIMWITHMAP_H
#define EAGL_FNANIMWITHMAP_H

#include "eagl/fnanim.h"

namespace EAGLAnim {

class AnimMemoryMap;

// Playback with a bound map. In progress: the retail table adds the map accessors.
class FnAnimWithMap : public FnAnim {
public:
    FnAnimWithMap();
    virtual ~FnAnimWithMap();
    virtual int GetDimension() const;
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual AnimMemoryMap* GetAnimMemoryMap();
    virtual const AnimMemoryMap* GetAnimMemoryMap() const;

protected:
    AnimMemoryMap* mMap;
};

} // namespace EAGLAnim

#endif
