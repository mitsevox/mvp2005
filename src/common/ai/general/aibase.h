// aibase.h: cAIBase, the base every role's AI derives from. The class name and this header's path
// are ours; neither is in the binary.
#ifndef AIBASE_H
#define AIBASE_H

// The base every role's AI derives from: one pure virtual (its vtable at 0x80660620, built by
// fn_8035AB00). Shared by the batter, fielder, pitcher, runner and ai_all objects.
// In progress: its name is ours and its own data, if any, is unknown.
class cAIBase {
public:
    virtual void EnterGame() = 0;
};

#endif
