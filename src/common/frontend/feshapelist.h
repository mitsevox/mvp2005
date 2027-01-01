// feshapelist.h: the picture on a menu screen that is one of several ("ShapeList" in the element
// type table). The class name is EA's type name with the front end's prefix; the rest is ours
// (evidence.tsv).
#ifndef FESHAPELIST_H
#define FESHAPELIST_H

#include "common/frontend/feitemlist.h"
#include "common/frontend/feshape.h"

// A picture that shows one of several textures, picked by the value each was added with.
class cFEShapeList : public cFEShape, public cFEItemList {
public:
    cFEShapeList(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                 int height, bool wraps, bool flipX, bool flipY, bool absolute, bool keepsX,
                 float alpha, float angle);

    virtual void Draw();

    virtual void SetValue(int value) { SetValueAt(GetIndex(), value); }
    virtual int GetValue() { return GetValueAt(GetIndex()); }

    virtual void Add(const char* texture, int value, bool find);
    // Whether the pictures look for their texture now or whenever they draw.
    virtual void SetFind(bool find);
    virtual const char* GetTextureAt(int index) { return mTextures[index]; }

    virtual bool Next();
    virtual bool Previous();
    virtual void Remove(int index);
    virtual void RemoveValue(int value);
    virtual void SetIndex(int index);
    virtual int FindValue(int value);
    virtual void SelectValue(int value);
    virtual void SetValueAt(int index, int value);
    virtual int GetValueAt(int index);
    virtual void AddTeam(int team);
    virtual void AddTeamByKey(unsigned int key);
    virtual void AddTeams(bool byTable);

private:
    char mTextures[37][5];
    char mPad179[3];
    int mValues[37];
    bool mFind;
};

#endif
