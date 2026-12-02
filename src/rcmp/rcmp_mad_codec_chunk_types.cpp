#include "rcmpbase.h"

namespace RCMP {

static const unsigned int ChunkTypes[] = {'MADm', 'MADe', 'MADk'};

// Let the movie streamer hand MAD picture chunks to this decoder.
bool MAD_CODEC_is_chunk_for_codec(unsigned int chunkType)
{
    for (unsigned int i = 0; i < sizeof(ChunkTypes) / sizeof(ChunkTypes[0]); ++i) {
        if (ChunkTypes[i] == chunkType)
            return true;
    }
    return false;
}

}
