#include "rcmpbase.h"

namespace RCMP {

// Identify the stream header that configures the VP6 decoder.
bool VP6_CODEC_is_head_chunk_for_codec(unsigned int chunkType)
{
    return chunkType == 'MVhd';
}

// Accept VP6 interframes and keyframes.
bool VP6_CODEC_is_chunk_for_codec(unsigned int chunkType)
{
    if (chunkType == 'MV0F' || chunkType == 'MV0K')
        return true;
    return false;
}

}
