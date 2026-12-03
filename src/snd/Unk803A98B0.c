// Stream timer code in the existing split.
#include "snd/cmn/sndcmn.h"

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
