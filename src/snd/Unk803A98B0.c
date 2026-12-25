#include "snd/cmn/sndcmn.h"

// For one to six channels, the place of each speaker in a stream's faders. -128 is a speaker without one.
signed char gStreamSpeakers[6][6] = {
    {0, -128, -128, -128, -128, -128},
    {1, 2, -128, -128, -128, -128},
    {-128, -128, -128, -128, -128, -128},
    {1, 2, 3, 4, -128, -128},
    {-128, -128, -128, -128, -128, -128},
    {1, 0, 2, 3, 4, 5},
};

namespace Snd {

// Detaches active faders before destroying the stream's source channels.
void StreamRemoveFaders(SNDSTREAMCHANNEL *stream) {
    for (int i = 0; i < 6; ++i) {
        StreamSourceChannelState *source = &stream->sourceChannelState[i];
        if (source->fader.incrementPerUpdate != 0.0f) {
            Util::RemoveVariableTimerClient(&source->fader.variableTimerClient);
        }
    }
}

} // namespace Snd
