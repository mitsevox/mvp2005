// realmem.h: EA's realcore memory functions. MEM_copy is realsystem's memcopy.cpp
// (librealsystemz.a in the FIFA 2005 and UEFA CL 04-05 maps, at 0x803FFA60 in MVP); its name and
// signature are MEM_copy__FPvPCvi at that address in the hp and nfsmw maps. The file name is ours.
#ifndef REALMEM_H
#define REALMEM_H

// Copies size bytes from source to destination.
void MEM_copy(void* destination, const void* source, int size);

#endif
