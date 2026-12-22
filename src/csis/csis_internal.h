#ifndef CSIS_INTERNAL_H
#define CSIS_INTERNAL_H

#include <csis/csis.h>

namespace Csis {

// An interface entry combines the name CRC and its registration generation into a handle key.
union InterfaceKey {
    struct {
        short crc;
        unsigned short generation;
    } parts;
    int value;
};

// The serialized name offset becomes a string pointer when its table is registered.
union InterfaceName {
    const char* pString;
    unsigned int offset;
};

// Published function and its callback list.
struct FunctionEntry {
    FunctionClient* pClients;
    InterfaceName name;
    InterfaceKey key;
};

// Published class and the callbacks run when an instance is constructed.
struct ClassEntry {
    ClassConstructorClient* pClients;
    InterfaceName name;
    InterfaceKey key;
};

// Shared variable and subscribers notified of value changes.
struct VariableEntry {
    GlobalVariableClient* pClients;
    Parameter value;
    InterfaceName name;
    InterfaceKey key;
};

// Backs the public Class handle with instance state and its callback lists.
struct ClassData {
    ClassEntry* pEntry;
    int refCount;
    MemberDataClient* pMemberClients;
    ClassDestructorClient* pDestructorClients;

    void SendParameters(Parameter* pParameters);
};

// Links published interface blocks together without moving their entry tables.
struct RegistryLink {
    RegistryLink* pNext;
    RegistryLink* pPrev;
};

// The interface blocks that the game has published, latest first.
struct RegistryList {
    RegistryList() : pHead(0) {}

    RegistryLink* pHead;
};

// In progress. The serialized interface header precedes its published entry tables.
struct Registry {
    char mPad0[0xA]; // Header words ahead of the observed entry counts.
    unsigned short numFunctions;
    unsigned short numClasses;
    unsigned short numVariables;
    short systemCrc;
    char mPad12[2]; // Header bytes between the CRC and entry table pointers.
    FunctionEntry* pFunctions;
    ClassEntry* pClasses;
    VariableEntry* pVariables;
    RegistryLink link;
};

// A registry's list link lives within the serialized interface header.
inline Registry* RegistryFromLink(RegistryLink* pLink)
{
    return (Registry*)((char*)pLink - offsetof(Registry, link));
}

// Prepends a subscriber; the client owns the storage for its list links.
template <class Client>
inline void LinkClient(Client*& pHead, Client* pClient)
{
    pClient->pNext = pHead;
    pClient->pPrev = 0;
    if (pHead)
        pHead->pPrev = pClient;
    pHead = pClient;
}

// Detaches a subscriber while keeping the rest of the list reachable.
template <class Client>
inline void UnlinkClient(Client*& pHead, Client* pClient)
{
    if (pClient == pHead)
        pHead = pClient->pNext;
    if (pClient->pPrev)
        pClient->pPrev->pNext = pClient->pNext;
    if (pClient->pNext)
        pClient->pNext->pPrev = pClient->pPrev;
}

} // namespace Csis

#endif
