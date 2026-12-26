#include "snd/cmn/sndunpack.h"

namespace Snd {

// How much of the last two samples each of the four predictors carries over.
float xafilterf[2][4] = {
    {0.0f, 0.9375f, 1.796875f, 1.53125f},
    {0.0f, 0.0f, -0.8125f, -0.859375f},
};

// The step of each nibble at each scale.
float xatablef[16][16] = {
    {0.0f, 4096.0f, 8192.0f, 12288.0f, 16384.0f, 20480.0f, 24576.0f, 28672.0f, -32768.0f, -28672.0f, -24576.0f, -20480.0f, -16384.0f, -12288.0f, -8192.0f, -4096.0f},
    {0.0f, 2048.0f, 4096.0f, 6144.0f, 8192.0f, 10240.0f, 12288.0f, 14336.0f, -16384.0f, -14336.0f, -12288.0f, -10240.0f, -8192.0f, -6144.0f, -4096.0f, -2048.0f},
    {0.0f, 1024.0f, 2048.0f, 3072.0f, 4096.0f, 5120.0f, 6144.0f, 7168.0f, -8192.0f, -7168.0f, -6144.0f, -5120.0f, -4096.0f, -3072.0f, -2048.0f, -1024.0f},
    {0.0f, 512.0f, 1024.0f, 1536.0f, 2048.0f, 2560.0f, 3072.0f, 3584.0f, -4096.0f, -3584.0f, -3072.0f, -2560.0f, -2048.0f, -1536.0f, -1024.0f, -512.0f},
    {0.0f, 256.0f, 512.0f, 768.0f, 1024.0f, 1280.0f, 1536.0f, 1792.0f, -2048.0f, -1792.0f, -1536.0f, -1280.0f, -1024.0f, -768.0f, -512.0f, -256.0f},
    {0.0f, 128.0f, 256.0f, 384.0f, 512.0f, 640.0f, 768.0f, 896.0f, -1024.0f, -896.0f, -768.0f, -640.0f, -512.0f, -384.0f, -256.0f, -128.0f},
    {0.0f, 64.0f, 128.0f, 192.0f, 256.0f, 320.0f, 384.0f, 448.0f, -512.0f, -448.0f, -384.0f, -320.0f, -256.0f, -192.0f, -128.0f, -64.0f},
    {0.0f, 32.0f, 64.0f, 96.0f, 128.0f, 160.0f, 192.0f, 224.0f, -256.0f, -224.0f, -192.0f, -160.0f, -128.0f, -96.0f, -64.0f, -32.0f},
    {0.0f, 16.0f, 32.0f, 48.0f, 64.0f, 80.0f, 96.0f, 112.0f, -128.0f, -112.0f, -96.0f, -80.0f, -64.0f, -48.0f, -32.0f, -16.0f},
    {0.0f, 8.0f, 16.0f, 24.0f, 32.0f, 40.0f, 48.0f, 56.0f, -64.0f, -56.0f, -48.0f, -40.0f, -32.0f, -24.0f, -16.0f, -8.0f},
    {0.0f, 4.0f, 8.0f, 12.0f, 16.0f, 20.0f, 24.0f, 28.0f, -32.0f, -28.0f, -24.0f, -20.0f, -16.0f, -12.0f, -8.0f, -4.0f},
    {0.0f, 2.0f, 4.0f, 6.0f, 8.0f, 10.0f, 12.0f, 14.0f, -16.0f, -14.0f, -12.0f, -10.0f, -8.0f, -6.0f, -4.0f, -2.0f},
    {0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, -8.0f, -7.0f, -6.0f, -5.0f, -4.0f, -3.0f, -2.0f, -1.0f},
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
};

}

namespace Snd {

// Reads one big-endian signed PCM sample from an unaligned packet.
static inline short readxasample(unsigned char *data) {
    union {
        unsigned char bytes[2];
        short sample;
    } sample;
    sample.bytes[0] = data[0];
    sample.bytes[1] = data[1];
    return sample.sample;
}

// Raw XA blocks carry two predictor seeds followed by uncompressed PCM.
void process_raw_block(MXAPACKETF *packet) {
    if (*packet->samples == 0xEE) {
        ++packet->samples;
        packet->state.history[0] = readxasample(packet->samples);
        packet->samples += 2;
        packet->state.history[1] = readxasample(packet->samples);
        packet->samples += 2;
        for (unsigned int i = 0; i < 28; ++i) {
            *packet->output = readxasample(packet->samples);
            ++packet->output;
            packet->samples += 2;
        }
    }
}

// Expands 28-sample XA blocks and carries the two predictor samples to the next block.
void decodexac(MXAPACKETF *packet) {
    packet->output[-2] = packet->state.history[1];
    packet->output[-1] = packet->state.history[0];
    while (packet->frames > 0) {
        if (*packet->samples == 0xEE) {
            process_raw_block(packet);
            packet->frames -= 28;
        } else {
            unsigned char header = *packet->samples;
            packet->frames -= 28;
            float previous = Snd::xafilterf[0][header >> 4];
            float older = Snd::xafilterf[1][header >> 4];
            float *codebook = Snd::xatablef[header & 15];
            ++packet->samples;
            for (int i = 0; i < 14; ++i) {
                unsigned char codes = packet->samples[i];
                packet->output[0] = packet->output[-2] * older + (packet->output[-1] * previous + codebook[codes >> 4]);
                packet->output[1] = packet->output[-1] * older + (packet->output[0] * previous + codebook[codes & 15]);
                packet->output += 2;
            }
            packet->samples += 14;
            packet->state.history[1] = packet->output[-2];
            packet->state.history[0] = packet->output[-1];
        }
    }
}

// Allocates XA decoder storage through the sound library's allocator.
void *CEAXABLKDecf::operator new(unsigned int size) {
    return Snd::CODANew(size);
}

// Returns XA decoder storage through the sound library's allocator.
void CEAXABLKDecf::operator delete(void *decoder) {
    Snd::CODADelete(decoder);
}

// Starts with no packet, no decoded samples waiting and a clear predictor history.
CEAXABLKDecf::CEAXABLKDecf() {
    bufferedFrames = frames = bytes = 0;
    packet.state.history[0] = 0.0f;
    packet.state.history[1] = 0.0f;
}

// Accepts a packet once the current packet is exhausted.
int CEAXABLKDecf::Feed(void *data, int bytes, int frames) {
    if (!data) {
        return -1;
    }
    if (this->frames) {
        return -1;
    }
    this->frames = frames;
    this->bytes = bytes;
    packet.samples = (unsigned char *)data;
    return 0;
}

// Delivers cached PCM first, then decodes whole blocks and keeps the unused tail.
int CEAXABLKDecf::Decode(float **output, int count) {
    int decoded = 0;
    packet.output = *output;
    if (!frames) {
        return 0;
    }
    if (count > frames) {
        count = frames;
    }
    if (bufferedFrames) {
        int copied = count;
        if (copied > bufferedFrames) {
            copied = bufferedFrames;
        }
        count -= copied;
        for (int i = 0; i < copied; ++i) {
            *packet.output = *bufferedSample;
            ++packet.output;
            ++bufferedSample;
        }
        decoded = copied;
        frames -= copied;
        bufferedFrames -= copied;
    }

    int blockFrames = count / 28 * 28;
    int tailFrames = count - blockFrames;
    packet.frames = blockFrames;
    if (blockFrames > 0) {
        decodexac(&packet);
        decoded += blockFrames;
        frames -= blockFrames;
    }
    if (tailFrames > 0) {
        float *destination = packet.output;
        packet.frames = tailFrames;
        packet.output = cache + 2;
        decodexac(&packet);
        frames -= tailFrames;
        bufferedSample = packet.output + packet.frames;
        bufferedFrames = -packet.frames;
        packet.output -= 28;
        for (int i = 0; i < tailFrames; ++i) {
            destination[i] = packet.output[i];
        }
        decoded += tailFrames;
    }
    if (frames <= 0) {
        bufferedFrames = 0;
    }
    return decoded;
}

// Saves both predictor samples for a subsequent loop restart.
XAFSTATE CEAXABLKDecf::GetState() {
    XAFSTATE saved;
    saved.history[0] = packet.state.history[0];
    saved.history[1] = packet.state.history[1];
    return saved;
}

// Restores the predictor history before resuming at the loop point.
void CEAXABLKDecf::SetState(XAFSTATE *saved) {
    packet.state.history[0] = saved->history[0];
    packet.state.history[1] = saved->history[1];
}

}
