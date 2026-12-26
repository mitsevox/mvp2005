// Both SN maps place sample bank installation in sbadd.o.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"

// Delivers each patch user-data block to registered clients, consuming the pending entries.
void SNDBANKI_userdatacallback(SNDIPATCHHEADER *header, int type) {
    while (header->numuserdata > 0) {
        int entry = --header->numuserdata;
        SNDUSERDATACBINFO info;
        info.type = type;
        info.pdata = header->puserdata[entry];
        info.size = header->userdatasize[entry];
        for (int client = 0; client < sndgs.numuserdataclients; ++client) {
            sndgs.userdataclient[client](&info);
        }
    }
}

// Keeps the bank locked until its samples are in ARAM and its patch offsets are resolved.
int SNDbankadd(int *handle, void *data) {
    BANKVER5 *bank = (BANKVER5 *)data;
    sndgs.bankremove = SNDbankremove;
    *handle = SNDBANKI_alloc();
    BANKLIST *entry = &sndgs.banklist[*handle];
    entry->phdr = bank;
    entry->locked = 1;
    entry->pspuram = 0;

    if (bank->spusize) {
        entry->pspuram = (void *)SNDPLATFORM_memalloc(SND_PLAYLOC_DSP, bank->spusize + 48);
        if (!entry->pspuram) {
            entry->phdr = 0;
            entry->locked = 0;
            return -6;
        }
        for (int offset = 0; offset < bank->spusize; offset += 4096) {
            int size = bank->spusize - offset;
            if (size > 4096) {
                size = 4096;
            }
            void *source = (char *)bank + bank->hdrsize + bank->iopcpusize + offset;
            void *destination = (char *)entry->pspuram + offset;
            int transfer = SNDPLATFORM_download(SND_PLAYLOC_DSP, source, destination, size);
            while (!SNDPLATFORM_downloadcomplete(transfer)) {}
        }
        int firstOffset = 0;
        for (int patch = 0; patch < bank->numpatches; ++patch) {
            if (bank->patch[patch]) {
                TAGGEDPATCH *header = (TAGGEDPATCH *)((char *)&bank->patch[patch] + (unsigned int)bank->patch[patch]);
                SNDBANKI_asyncresolvepatch(SND_PLAYLOC_DSP, header, (char *)entry->pspuram, &firstOffset);
            }
        }
    }

    entry->locked = 0;
    return bank->spusize || bank->iopcpusize ? SNDBANK_KEEPHEADER : SNDBANK_KEEPALL;
}
