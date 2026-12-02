// device.cpp: libeaglSNz.a(device.o) in the FIFA 2005 and UEFA CL 04-05 maps; the file name is
// theirs. The GameCube device: building it and its parts. In progress: the destructor
// (0x803D7B40) and Init (0x803D7D20), which register and release EAGL's loadable object types
// through the dynamic loader and symbol pool, stay in asm. The object's .data is not split.
#include "eagl/device.h"

using namespace EAGL;
using namespace EAGLInternal;

// Sets the log verbosity for the GameCube device extension.
VerbosityControl DeviceExtension::sVerbosityControl(3);

// The device; the one made last is the current one.
Device::Device() : EXTENSION_OBJ(this) {
    DevicePrivate::gpCurrentDevice = this;
}

// No render targets yet.
DevicePrivate::DevicePrivate() {
    mFirstRenderContext = 0;
    mAmInitialized = false;
}

// Nothing to release.
DevicePrivate::~DevicePrivate() {
}

// The platform part of the device; on GameCube it holds only its owner.
DeviceExtension::DeviceExtension(Device* baseObject) : mpBaseObject(baseObject) {
}

// Nothing to release.
DeviceExtension::~DeviceExtension() {
}
