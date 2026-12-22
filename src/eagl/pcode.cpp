// libeaglSNz.a(pcode.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// Reads the command bytes stored with a primitive before its render method draws it.
#include "eagl/pcode.h"
#include "eagl/gcbuffer.h"
#include "eagl/geoprim.h"
#include "eagl/model.h"
#include "eagl/rendercontext.h"
#include "eagl/rendermethod.h"

using namespace EAGL;

namespace EAGLInternal {

// How far each command reaches in the byte stream. Zero marks the ones that end in a list.
unsigned char pcodestride[NUM_PCODE_INSTRUCTIONS + 1] = {1, 1, 6, 0, 0, 0, 2, 0, 0, 9};

// Works out what a primitive needs before it can be drawn: which of its arrays moved, which go
// through the volatile buffer this frame, and whether the last primitive left the GPU set up for it.
void ProcessPCode(PCodeData& data, GeoPrim* prim, int compBlockPair) {
    data.pairs = (GeoPrimPair*)(prim + 1);
    data.handBuilt = false;
    data.newRenderMethod = data.identifier != GeoPrim::gLastIdentifier;
    GeoPrim::gLastIdentifier = data.identifier;
    data.useFastDisplayList = true;

    int i;
    for (i = 0; i < 24; i++) {
        data.use8bitIndices[i] = false;
    }
    if (data.newRenderMethod) {
        for (i = 0; i < 8; i++) {
            data.textureChange[i] = true;
        }
        if (RenderMethod::gCleanUpFunction) {
            RenderMethod::gCleanUpFunction();
            RenderMethod::gCleanUpFunction = 0;
        }
    } else {
        for (i = 0; i < 8; i++) {
            data.textureChange[i] = false;
        }
    }

    GCBuffer* buffer = RenderContextExtension::GetCurrentVolatileBuffer();
    int size = 0;
    char* dest;
    unsigned char* pcode = prim->mpcode;
    if (!pcode) {
        pcode = data.defaultPCode;
        data.handBuilt = true;
    }
    data.variationStrides = 0;

    int code;
    while ((code = *pcode) != nil) {
        if (code == TEXTURE_CHANGED) {
            data.textureChange[pcode[1]] = true;
            data.useFastDisplayList = false;
            pcode += 2;
        } else if (code == SETUP_DISPLAYLIST_PTR) {
            data.pDisplayList = *(unsigned char**)(pcode + 1);
            data.displayListLen = *(unsigned int*)(pcode + 5);
            pcode += 9;
        } else if (code == USE_8BIT_INDICES) {
            data.use8bitIndices[pcode[1]] = true;
            pcode += 2;
        } else if (code == VARIATION_STRIDE) {
            // Step an argument on to the current variation's copy.
            if (!data.variationStrides) {
                data.variationStrides = pcode;
            }
            int index = pcode[1];
            int stride = *(int*)(pcode + 2);
            data.pairs[index].data = (char*)data.pairs[index].data + stride * CurrentVariation;
            pcode += 6;
        } else if (code == SETUP_VOLATILES) {
            // Copy the arrays that changed since the last primitive into the volatile buffer.
            buffer->Align(32);
            dest = buffer->mcurpos;
            char* start = dest;
            unsigned char* list = pcode + 1;
            if (data.newRenderMethod) {
                for (unsigned char n = 0; n < data.numVolatiles; n++) {
                    data.lastVolatileSource[n] = 0;
                }
            }
            int sizes[64];
            pcode = list;
            i = 0;
            while (pcode[i * 2] != 0xFF) {
                if (data.lastVolatileSource[i] != data.pairs[pcode[i * 2]].data) {
                    sizes[i] = data.pairs[pcode[i * 2]].count * pcode[i * 2 + 1];
                    size += sizes[i];
                    data.volatileData[i] = dest;
                    dest += sizes[i];
                }
                i++;
            }
            if (size) {
                RenderContextExtension::StartDataStuffing(start, size);
                i = 0;
                while (list[i * 2] != 0xFF) {
                    if (data.lastVolatileSource[i] != data.pairs[list[i * 2]].data) {
                        RenderContextExtension::StuffData(data.pairs[list[i * 2]].data, sizes[i]);
                        data.lastVolatileSource[i] = data.pairs[list[i * 2]].data;
                    }
                    i++;
                }
                RenderContextExtension::StopDataStuffing();
                buffer->mcurpos += size;
            }
            pcode = list + (i * 2 + 2);
        } else if (code == SETUP_NOUPLOADS_CONSTANT_SIZE) {
            // Set aside room in the volatile buffer for the render method to fill in itself.
            buffer->Align(32);
            pcode++;
            dest = buffer->mcurpos;
            int total = 0;
            i = 0;
            unsigned char* entry = pcode;
            pcode += 3;
            while (*(unsigned short*)entry) {
                data.noUploadsConstantSize[i++] = dest;
                int bytes = *(unsigned short*)entry * entry[2];
                bytes = (bytes + 31) & ~31;
                entry = pcode;
                pcode += 3;
                dest += bytes;
                total += bytes;
            }
            buffer->mcurpos += total;
        } else if (code == SETUP_NOUPLOADS_VARIABLE_SIZE) {
            // The same, with the element count read from one of the primitive's arguments.
            buffer->Align(32);
            pcode++;
            dest = buffer->mcurpos;
            int total = 0;
            i = 0;
            unsigned char* entry = pcode;
            pcode += 2;
            while (*entry != 0xFF) {
                data.noUploadsVariableSize[i++] = dest;
                int bytes = ((int*)data.pairs[*entry].data)[1] * entry[1];
                bytes = (bytes + 31) & ~31;
                entry = pcode;
                pcode += 2;
                dest += bytes;
                total += bytes;
            }
            buffer->mcurpos += total;
        } else {
            pcode += pcodestride[*pcode];
        }
    }

    if (compBlockPair == -1) {
        data.compBlockIdx = 0;
    } else {
        data.compBlockIdx = *(short*)data.pairs[compBlockPair].data;
    }
    data.firstPacket = data.newRenderMethod || data.compBlockIdx != GeoPrim::gLastCompBlockIdx;
    if (data.useFastDisplayList) {
        data.useFastDisplayList = !data.firstPacket;
    }
    GeoPrim::gLastCompBlockIdx = data.compBlockIdx;
}

} // namespace EAGLInternal
