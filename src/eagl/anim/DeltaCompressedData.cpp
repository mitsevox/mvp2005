#include "eagl/anim/DeltaCompressedData.h"

#include <string.h>

namespace EAGLAnim {

// Brings a run of the channels from one frame to a later one by adding the packed steps in between.
// Going back, or without a frame to start from, it begins again with the first frame. The previous
// values can be in the same place as the new ones. EA's mistake in the 4-bit form: two channels
// share a byte, but the start is added as if each had its own, so a run that doesn't start at
// channel 0 gets other channels' steps. A run of one channel with an odd number gets none at all.
void DeltaCompressedData::DecompressValues(int start, int count, int from, int to,
                                           const float* previous, float* values) const {
    int i;
    const ChannelRange* range;
    unsigned char pair;
    if (to == from) {
        return;
    }
    const ChannelRange* allRanges = mRanges;
    const ChannelRange* ranges = allRanges + start;
    if (to < from || to == 0 || from == -1) {
        range = ranges;
        for (i = 0; i < count; i++) {
            values[i] = range->mFirst;
            range++;
        }
        from = 0;
    } else if (values != previous) {
        memcpy(values, previous, count * sizeof(float));
    }
    if (to == 0) {
        return;
    }
    const unsigned char* steps = (const unsigned char*)(allRanges + mNumChannels);
    switch (mNumBits) {
    case 16: {
        const unsigned short* step = (const unsigned short*)steps + from * mNumChannels + start;
        for (int frame = from; frame < to; frame++) {
            range = ranges;
            for (i = 0; i < count; i++) {
                values[i] += *step * range->mScale + range->mBase;
                step++;
                range++;
            }
        }
        break;
    }
    case 8: {
        const unsigned char* step = steps + from * mNumChannels + start;
        for (int frame = from; frame < to; frame++) {
            range = ranges;
            for (i = 0; i < count; i++) {
                values[i] += *step * range->mScale + range->mBase;
                step++;
                range++;
            }
        }
        break;
    }
    case 4: {
        const unsigned char* step = steps + from * ((mNumChannels + 1) / 2) + start;
        int last = count - 1;
        if (!(start & 1)) {
            for (int frame = from; frame < to; frame++) {
                range = ranges;
                i = 0;
                while (i < last) {
                    pair = *step++;
                    values[i] += (pair & 15) * range->mScale + range->mBase;
                    range++;
                    i++;
                    values[i] += (pair >> 4) * range->mScale + range->mBase;
                    range++;
                    i++;
                }
                if (count & 1) {
                    pair = *step++;
                    values[i] += (pair & 15) * range->mScale + range->mBase;
                }
            }
        } else {
            for (int frame = from; frame < to; frame++) {
                range = ranges;
                i = 0;
                if (i < last) {
                    pair = *step++;
                    values[i] += (pair >> 4) * range->mScale + range->mBase;
                    range++;
                    i++;
                }
                while (i < last) {
                    pair = *step++;
                    values[i] += (pair & 15) * range->mScale + range->mBase;
                    range++;
                    i++;
                    values[i] += (pair >> 4) * range->mScale + range->mBase;
                    range++;
                    i++;
                }
                if (last & 1) {
                    pair = *step++;
                    values[i] += (pair & 15) * range->mScale + range->mBase;
                }
            }
        }
        break;
    }
    }
}

// The same for all channels, with only a part of the last steps and with the values put where the
// index list says. Each entry of the list is for a group of channels. EA's mistake in the 4-bit
// form: low is true for the starts 0 and 1 only, where it should be true for every even start. The
// players always start at 0.
void DeltaCompressedData::DecompressValuesIndexed(int start, int count, int from, int to,
                                                  const float* previous, float* values,
                                                  int groupSize, unsigned short* indices,
                                                  float weight) const {
    int frame;
    int i;
    if (to == from) {
        return;
    }
    count /= groupSize;
    const ChannelRange* allRanges = mRanges;
    const ChannelRange* ranges = allRanges + start;
    if (to == 0 || from == -1 || to < from) {
        const ChannelRange* range = ranges;
        for (i = 0; i < count; i++) {
            unsigned short index = indices[i];
            for (int j = 0; j < groupSize; j++) {
                values[index + j] = range->mFirst;
                range++;
            }
        }
        from = 0;
    } else {
        int channel = 0;
        for (i = 0; i < count; i++) {
            unsigned short index = indices[i];
            for (int j = 0; j < groupSize; j++) {
                values[index + j] = previous[channel++];
            }
        }
    }
    if (to == 0) {
        return;
    }
    const unsigned char* steps = (const unsigned char*)(allRanges + mNumChannels);
    switch (mNumBits) {
    case 16: {
        const unsigned short* step = (const unsigned short*)steps + from * mNumChannels;
        for (frame = from; frame < to; frame++) {
            const ChannelRange* range = ranges;
            for (i = 0; i < count; i++) {
                unsigned short index = indices[i];
                for (int j = 0; j < groupSize; j++) {
                    values[index + j] += (*step * range->mScale + range->mBase) * weight;
                    step++;
                    range++;
                }
            }
        }
        break;
    }
    case 8: {
        const unsigned char* step = steps + from * mNumChannels;
        for (frame = from; frame < to; frame++) {
            const ChannelRange* range = ranges;
            for (i = 0; i < count; i++) {
                unsigned short index = indices[i];
                for (int j = 0; j < groupSize; j++) {
                    values[index + j] += (*step * range->mScale + range->mBase) * weight;
                    step++;
                    range++;
                }
            }
        }
        break;
    }
    case 4: {
        const unsigned char* step = steps + from * ((mNumChannels + 1) / 2);
        bool low = !(start & ~1);
        for (frame = from; frame < to; frame++) {
            const ChannelRange* range = ranges;
            for (i = 0; i < count; i++) {
                unsigned short index = indices[i];
                for (int j = 0; j < groupSize; j++) {
                    unsigned char value = *step;
                    if (low) {
                        value &= 15;
                    } else {
                        value >>= 4;
                        step++;
                    }
                    low = !low;
                    values[index + j] += (value * range->mScale + range->mBase) * weight;
                    range++;
                }
            }
            if (!low) {
                step++;
                low = true;
            }
        }
        break;
    }
    }
}

// DecompressValues for a selection of the groups. The other values stay as they are. There is no
// 4-bit form.
void DeltaCompressedData::DecompressValues(int groupSize, int from, int to, const float* previous,
                                           float* values, int numGroups,
                                           const unsigned short* groups) const {
    int i;
    int j;
    int channel;
    if (to == from) {
        return;
    }
    const ChannelRange* allRanges = mRanges;
    if (to < from || to == 0 || from == -1) {
        for (i = 0; i < numGroups; i++) {
            channel = groups[i] * groupSize;
            const ChannelRange* range = allRanges + channel;
            for (j = 0; j < groupSize; j++) {
                values[channel + j] = range->mFirst;
                range++;
            }
        }
        from = 0;
    } else if (values != previous) {
        for (i = 0; i < numGroups; i++) {
            channel = groups[i] * groupSize;
            for (j = 0; j < groupSize; j++) {
                values[channel + j] = previous[channel + j];
            }
        }
    }
    if (to == 0) {
        return;
    }
    const unsigned char* steps = (const unsigned char*)(allRanges + mNumChannels);
    switch (mNumBits) {
    case 16:
        for (; from < to; from++) {
            for (i = 0; i < numGroups; i++) {
                channel = groups[i] * groupSize;
                const unsigned short* step =
                    (const unsigned short*)steps + from * mNumChannels + channel;
                const ChannelRange* range = allRanges + channel;
                for (j = 0; j < groupSize; j++) {
                    values[channel + j] += *step * range->mScale + range->mBase;
                    step++;
                    range++;
                }
            }
        }
        break;
    case 8:
        for (; from < to; from++) {
            for (i = 0; i < numGroups; i++) {
                channel = groups[i] * groupSize;
                const unsigned char* step = steps + from * mNumChannels + channel;
                const ChannelRange* range = allRanges + channel;
                for (j = 0; j < groupSize; j++) {
                    values[channel + j] += *step * range->mScale + range->mBase;
                    step++;
                    range++;
                }
            }
        }
        break;
    }
}

// DecompressValuesIndexed for a selection of the groups. There is no 4-bit form.
void DeltaCompressedData::DecompressValuesIndexed(int from, int to, const float* previous,
                                                  float* values, int groupSize,
                                                  unsigned short* indices, float weight,
                                                  int numGroups,
                                                  const unsigned short* groups) const {
    int i;
    int j;
    int first; // The first of the group, in the track and then in the values.
    if (to == from) {
        return;
    }
    const ChannelRange* allRanges = mRanges;
    if (to == 0 || from == -1 || to < from) {
        for (i = 0; i < numGroups; i++) {
            const ChannelRange* range = allRanges + groups[i] * groupSize;
            first = indices[groups[i]];
            for (j = 0; j < groupSize; j++) {
                values[first + j] = range->mFirst;
                range++;
            }
        }
        from = 0;
    } else {
        for (i = 0; i < numGroups; i++) {
            first = indices[groups[i]];
            for (j = 0; j < groupSize; j++) {
                values[first + j] = previous[groups[i] * groupSize + j];
            }
        }
    }
    if (to == 0) {
        return;
    }
    const unsigned char* steps = (const unsigned char*)(allRanges + mNumChannels);
    switch (mNumBits) {
    case 16:
        for (; from < to; from++) {
            for (i = 0; i < numGroups; i++) {
                first = groups[i] * groupSize;
                const unsigned short* step =
                    (const unsigned short*)steps + from * mNumChannels + first;
                const ChannelRange* range = allRanges + first;
                first = indices[groups[i]];
                for (j = 0; j < groupSize; j++) {
                    values[first + j] += (*step * range->mScale + range->mBase) * weight;
                    step++;
                    range++;
                }
            }
        }
        break;
    case 8:
        for (; from < to; from++) {
            for (i = 0; i < numGroups; i++) {
                first = groups[i] * groupSize;
                const unsigned char* step = steps + from * mNumChannels + first;
                const ChannelRange* range = allRanges + first;
                first = indices[groups[i]];
                for (j = 0; j < groupSize; j++) {
                    values[first + j] += (*step * range->mScale + range->mBase) * weight;
                    step++;
                    range++;
                }
            }
        }
        break;
    }
}

} // namespace EAGLAnim
