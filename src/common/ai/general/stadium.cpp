// The ballpark actor, its lighting, and the names of the stadium assets.
// Retail calls to Random at 0x80182600 and 0x80182A98 carry the stadium.cpp path.
// The inner source placement of the lighting and asset helpers is provisional.
#include "common/ai/general/stadium.h"
#include <string.h>

// The packed tint the scene passes to the irradiance blend.
EAGL::Colour cStadium::GetIrradianceColour()
{
    return mIrradianceColour;
}

// Asset keys in stadium selection order, including the separately indexed night variants.
static const char* gStadiumAssetNames[] = {
    "arliday", "bankday", "bushday", "comeday", "usceday", "coorday",
    "crosday", "dodgday", "anahday", "fenwday", "forbday", "gabaday",
    "grifday", "jacoday", "kaufday", "millday", "minuday", "netwday",
    "orioday", "sbcpday", "petoday", "citiday", "pncpday", "poloday",
    "propday", "safeday", "sheaday", "shibday", "skydday", "spotday",
    "turnday", "wrigday", "yankday", "a001day", "venuday", "a002day",
    "a003day", "min1day", "min2day", "fencday", "rfksday", "arlinite",
    "banknite", "bushnite", "comenite", "uscenite", "coornite", "dodgnite",
    "anahnite", "fenwnite", "gabanite", "jaconite", "kaufnite", "millnite",
    "minunite", "netwnite", "orionite", "sbcpnite", "petonite", "citinite",
    "pncpnite", "propnite", "safenite", "sheanite", "skydnite", "tigrnite",
    "turnnite", "wrignite", "yanknite", "astrdome", "metrdome", "olymdome",
    "tropdome", "veteday", "qualnite", "clevday", "metpnite", "hiranite",
    "aaa1nite", "aaa2nite", "aaa3nite", "aa01nite", "aa02nite", "aa03nite",
    "rfksnite", "venunite", "cineday",
};

// Writes the selected stadium asset key for callers building its resource paths.
void CopyStadiumAssetName(char* output, int stadium)
{
    strcpy(output, gStadiumAssetNames[stadium]);
}
