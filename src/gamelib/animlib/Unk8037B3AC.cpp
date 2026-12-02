#include "gamelib/tunables.h"
#include "common/animation/animationevent.h"

extern "C" {
void fn_8037B92C(cTunables* tunable, const char* name);
void fn_8037B9D4(cTunables* tunable, unsigned int typeId);
void fn_8037BC28(const char* record, int type, const char* kind, const char* name,
                 void* value, const char* options, const char* def, int length);
void fn_8037BCC0(const char* record, const char* group);
void fn_8037BD34(const char* record, const char* group);
}

// Registers the record under the hash of its class name.
cTunables::cTunables(const char* name)
{
    fn_8037B92C(this, name);
}

// Registers the record with a precomputed class ID.
cTunables::cTunables(unsigned int typeId)
{
    fn_8037B9D4(this, typeId);
}

// The base has no value storage to release.
cTunables::~cTunables()
{
}

// Exposes a Boolean value to the tuning system.
void cTunables::AddBool(const char* name, bool* value, const char* range, const char* def)
{
    AddMember(4, 0, name, value, range, def, 0);
}

// Exposes an integer value with its range and default text.
void cTunables::AddInt(const char* name, int* value, const char* range, const char* def)
{
    AddMember(1, 0, name, value, range, def, 0);
}

// Exposes a floating-point value with its range and default text.
void cTunables::AddFloat(const char* name, float* value, const char* range, const char* def)
{
    AddMember(5, 0, name, value, range, def, 0);
}

// Registers text and, when provided, the destination buffer's limit.
void cTunables::AddString(const char* name, char* value, int maxLength, const char* text)
{
    AddMember(6, 0, name, value, text, 0, maxLength);
}

// A named reference accepts records from the supplied types.
void cTunables::AddHash(const char* name, unsigned int* value, const char* typeNames)
{
    AddMember(11, 0, name, value, typeNames, 0, 0);
}

// The stored value is the selected name's hash.
void cTunables::AddHashEnum(const char* name, unsigned int* value, const char* choices)
{
    AddMember(8, 0, name, value, choices, 0, 0);
}

// Registers an ordinal selection using the four-argument format.
void cTunables::AddEnum(const char* name, int* value, const char* choices, const char* extra)
{
    AddMember(13, 0, name, value, choices, extra, 0);
}

// Stores the chosen item's position in the choice list.
void cTunables::AddEnum(const char* name, int* value, const char* choices)
{
    AddMember(10, 0, name, value, choices, 0, 0);
}

// Leaves text conversion to the registered value's parser.
void cTunables::AddParsable(const char* kind, const char* name, cParsable* value, const char* format)
{
    AddMember(12, kind, name, value, format, 0, 0);
}

// Queries the record's name hook before forwarding the member registration.
void cTunables::AddMember(int type, const char* kind, const char* name, void* value,
                         const char* options, const char* def, int length)
{
    fn_8037BC28(GetName(), type, kind, name, value, options, def, length);
}

// Tags have no effect in this build.
void cTunables::SetTag(const char*)
{
}

// Starts a named group within this record's registration.
void cTunables::BeginGroup(const char* group)
{
    fn_8037BCC0(GetName(), group);
}

// Closes the corresponding named group.
void cTunables::EndGroup(const char* group)
{
    fn_8037BD34(GetName(), group);
}

// The base record supplies no action for this hook.
void cTunables::Slot6()
{
}

// The base record supplies no action for this hook.
void cTunables::Slot7()
{
}

// A record without derived state needs no reset here.
void cTunables::Slot8()
{
}

// The base record supplies no action for this hook.
void cTunables::Slot9()
{
}

// The base record supplies no value for this hook.
int cTunables::Slot10()
{
    return 0;
}

// The base event supplies no receiver for a position or rotation.
cAnimationTransformEvent* cAnimationEvent::GetTransformEvent()
{
    return 0;
}

// Concrete events can expose their settings for tuning.
void cAnimationEvent::Register()
{
}

// Animation events supply a nonzero value for the inherited tuning hook.
int cAnimationEvent::Slot10()
{
    return 1;
}
