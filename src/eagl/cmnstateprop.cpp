// libeaglSNz.a(cmnstateprop.o) in the FIFA 2005 and UEFA CL 04-05 SN maps.
#include "eagl/cmnstateprop.h"
#include "eagl/printmessage.h"
#include "eagl/state.h"
#include "libc/stdio.h"
#include "libc/stdlib.h"

namespace EAGLInternal {

// Converts the named values in a rendering property to their common state codes.
int StringToCommonStateEnum(const char* name) {
    if (strncmp(name, "EAGL::PT_", 9) == 0) {
        if (strcmp(name, "EAGL::PT_POINTLIST") == 0) {
            return EAGL::PT_POINTLIST;
        }
        if (strcmp(name, "EAGL::PT_LINELIST") == 0) {
            return EAGL::PT_LINELIST;
        }
        if (strcmp(name, "EAGL::PT_LINESTRIP") == 0) {
            return EAGL::PT_LINESTRIP;
        }
        if (strcmp(name, "EAGL::PT_LINELOOP") == 0) {
            return EAGL::PT_LINELOOP;
        }
        if (strcmp(name, "EAGL::PT_TRIANGLELIST") == 0) {
            return EAGL::PT_TRIANGLELIST;
        }
        if (strcmp(name, "EAGL::PT_TRIANGLESTRIP") == 0) {
            return EAGL::PT_TRIANGLESTRIP;
        }
        if (strcmp(name, "EAGL::PT_TRIANGLEFAN") == 0) {
            return EAGL::PT_TRIANGLEFAN;
        }
        if (strcmp(name, "EAGL::PT_QUADLIST") == 0) {
            return EAGL::PT_QUADLIST;
        }
        if (strcmp(name, "EAGL::PT_QUADSTRIP") == 0) {
            return EAGL::PT_QUADSTRIP;
        }
        if (strcmp(name, "EAGL::PT_POLYGON") == 0) {
            return EAGL::PT_POLYGON;
        }
        if (strcmp(name, "EAGL::PT_SPRITE") == 0) {
            return EAGL::PT_SPRITE;
        }
    } else if (strncmp(name, "EAGL::S_", 8) == 0) {
        if (strcmp(name, "EAGL::S_FLAT") == 0) {
            return EAGL::S_FLAT;
        }
        if (strcmp(name, "EAGL::S_GOURAUD") == 0) {
            return EAGL::S_GOURAUD;
        }
        if (strcmp(name, "EAGL::S_SPECULAR") == 0) {
            return EAGL::S_SPECULAR;
        }
    } else if (strncmp(name, "EAGL::ABM_", 10) == 0) {
        if (strcmp(name, "EAGL::ABM_OFF") == 0) {
            return EAGL::ABM_OFF;
        }
        if (strcmp(name, "EAGL::ABM_BLEND") == 0) {
            return EAGL::ABM_BLEND;
        }
        if (strcmp(name, "EAGL::ABM_ADD") == 0) {
            return EAGL::ABM_ADD;
        }
        if (strcmp(name, "EAGL::ABM_ATTENUATE") == 0) {
            return EAGL::ABM_ATTENUATE;
        }
        if (strcmp(name, "EAGL::ABM_MODULATE") == 0) {
            return EAGL::ABM_MODULATE;
        }
        if (strcmp(name, "EAGL::ABM_SUBTRACT") == 0) {
            return EAGL::ABM_SUBTRACT;
        }
        if (strcmp(name, "EAGL::ABM_CUSTOM") == 0) {
            return EAGL::ABM_CUSTOM;
        }
    } else if (strncmp(name, "EAGL::ATM_", 10) == 0) {
        if (strcmp(name, "EAGL::ATM_NEVER") == 0) {
            return EAGL::ATM_NEVER;
        }
        if (strcmp(name, "EAGL::ATM_ALWAYS") == 0) {
            return EAGL::ATM_ALWAYS;
        }
        if (strcmp(name, "EAGL::ATM_LESS") == 0) {
            return EAGL::ATM_LESS;
        }
        if (strcmp(name, "EAGL::ATM_LEQUAL") == 0) {
            return EAGL::ATM_LEQUAL;
        }
        if (strcmp(name, "EAGL::ATM_EQUAL") == 0) {
            return EAGL::ATM_EQUAL;
        }
        if (strcmp(name, "EAGL::ATM_GEQUAL") == 0) {
            return EAGL::ATM_GEQUAL;
        }
        if (strcmp(name, "EAGL::ATM_GREATER") == 0) {
            return EAGL::ATM_GREATER;
        }
        if (strcmp(name, "EAGL::ATM_NOTEQUAL") == 0) {
            return EAGL::ATM_NOTEQUAL;
        }
    } else if (strncmp(name, "EAGL::TM_", 9) == 0) {
        if (strcmp(name, "EAGL::TM_OPAQUE") == 0) {
            return EAGL::TM_OPAQUE;
        }
        if (strcmp(name, "EAGL::TM_ALPHA") == 0) {
            return EAGL::TM_ALPHA;
        }
        if (strcmp(name, "EAGL::TM_CHROMAKEY") == 0) {
            return EAGL::TM_CHROMAKEY;
        }
    } else if (strncmp(name, "EAGL::DTM_", 10) == 0) {
        if (strcmp(name, "EAGL::DTM_NEVER") == 0) {
            return EAGL::DTM_NEVER;
        }
        if (strcmp(name, "EAGL::DTM_ALWAYS") == 0) {
            return EAGL::DTM_ALWAYS;
        }
        if (strcmp(name, "EAGL::DTM_NOTEQUAL") == 0) {
            return EAGL::DTM_NOTEQUAL;
        }
        if (strcmp(name, "EAGL::DTM_LESS") == 0) {
            return EAGL::DTM_LESS;
        }
        if (strcmp(name, "EAGL::DTM_LEQUAL") == 0) {
            return EAGL::DTM_LEQUAL;
        }
        if (strcmp(name, "EAGL::DTM_EQUAL") == 0) {
            return EAGL::DTM_EQUAL;
        }
        if (strcmp(name, "EAGL::DTM_GEQUAL") == 0) {
            return EAGL::DTM_GEQUAL;
        }
        if (strcmp(name, "EAGL::DTM_GREATER") == 0) {
            return EAGL::DTM_GREATER;
        }
    } else if (strncmp(name, "EAGL::TCT_", 10) == 0) {
        if (strcmp(name, "EAGL::TCT_STQ") == 0) {
            return EAGL::TCT_STQ;
        }
        if (strcmp(name, "EAGL::TCT_UV") == 0) {
            return EAGL::TCT_UV;
        }
    } else if (strncmp(name, "EAGL::CD_", 9) == 0) {
        if (strcmp(name, "EAGL::CD_CLOCKWISE") == 0) {
            return EAGL::CD_CLOCKWISE;
        }
        if (strcmp(name, "EAGL::CD_COUNTERCLOCKWISE") == 0) {
            return EAGL::CD_COUNTERCLOCKWISE;
        }
    } else if (strncmp(name, "EAGL::DBT_", 10) == 0) {
        if (strcmp(name, "EAGL::DBT_NONE") == 0) {
            return 0;
        }
        if (strcmp(name, "EAGL::DBT_Z") == 0) {
            return 1;
        }
        if (strcmp(name, "EAGL::DBT_W") == 0) {
            return 2;
        }
    }
    EAGL::PrintMessage(0, "INTERNAL ERROR: Invalid GeoPrimState function parameter '%s'\n", name);
    return 0;
}

// Applies the common one-argument property settings to a primitive's render state.
void HandleDefaultStateProp(EAGL::GeoPrimState& state, const Property& property) {
    if (property.Matches("SetPrimitiveType", 1)) {
        state.SetPrimitiveType((EAGL::PrimitiveType)StringToCommonStateEnum(property.mArguments[0]));
    } else if (property.Matches("SetShading", 1)) {
        state.SetShading((EAGL::Shading)StringToCommonStateEnum(property.mArguments[0]));
    } else if (property.Matches("SetCullEnable", 1)) {
        state.SetCullEnable(strcmp(property.mArguments[0], "true") == 0);
    } else if (property.Matches("SetTextureEnable", 1)) {
        state.SetTextureEnable(strcmp(property.mArguments[0], "true") == 0);
    } else if (property.Matches("SetTextureCoordType", 1)) {
        state.SetTextureCoordType((EAGL::TextureCoordType)StringToCommonStateEnum(property.mArguments[0]));
    } else if (property.Matches("SetDepthTestMethod", 1)) {
        state.SetDepthTestMethod((EAGL::DepthTestMethod)StringToCommonStateEnum(property.mArguments[0]));
    } else if (property.Matches("SetTransparencyMethod", 1)) {
        state.SetTransparencyMethod((EAGL::TransparencyMethod)StringToCommonStateEnum(property.mArguments[0]));
    } else if (property.Matches("SetChromaColour", 1)) {
        unsigned int colour;
        sscanf(property.mArguments[0], "0x%x", &colour);
        state.SetChromaColour(EAGL::Colour(colour));
    } else if (property.Matches("SetAlphaBlendMode", 1)) {
        state.SetAlphaBlendMode((EAGL::AlphaBlendMode)StringToCommonStateEnum(property.mArguments[0]));
    } else if (property.Matches("SetAlphaTestEnable", 1)) {
        state.SetAlphaTestEnable(strcmp(property.mArguments[0], "true") == 0);
    } else if (property.Matches("SetAlphaCompareValue", 1)) {
        state.SetAlphaCompareValue(atoi(property.mArguments[0]));
    } else if (property.Matches("SetAlphaTestMethod", 1)) {
        state.SetAlphaTestMethod((EAGL::AlphaTestMethod)StringToCommonStateEnum(property.mArguments[0]));
    }
}

} // namespace EAGLInternal
