// Both SN maps place the bank loader and the AEMS global in saemsamb.o.
#include "snd/cmn/saemsi.h"

// Holds the loaded module banks, their timer clients, and the free and active streams.
AemsDef::SNDAEMS sndaems;

// Loads a bank of sound events: adds the sample banks it holds, moves what has to stay in memory to the block the
// caller gives, and connects its events. Returns the bank's handle.
int SNDAEMS_addmodulebank(void *bankData, char *streamFileName, int streamFileOffset, void *(*allocate)(void *, int, int)) {
    AemsDef::ModuleBank *bank = (AemsDef::ModuleBank *)bankData;
    AemsDef::ModuleBank *resident = bank;
    int sfxBank = 0;
    int midiBank = 0;
    int result;
    int size;

    if (sndaems.logaddmodulebank) {
        sndaems.logaddmodulebank();
    }
    bank->modulebankhandle = SNDAEMSI_createmodulebankhandle();
    if (bank->sfxbankoffset) {
        sfxBank = SNDbankadd(&bank->sfxbhandle, (char *)bank + bank->sfxbankoffset);
        if (sfxBank < 0) {
            result = sfxBank;
            goto fail;
        }
    }
    if (bank->midibankoffset) {
        midiBank = SNDbankadd(&bank->midibhandle, (char *)bank + bank->midibankoffset);
        if (midiBank < 0) {
            result = midiBank;
            goto fail;
        }
    }

    size = bank->residentsize;
    if (sfxBank == SNDBANK_KEEPHEADER) {
        size += SNDbankheadersize(bank->sfxbhandle);
    } else {
        size += bank->sfxbanksizepadded;
    }
    {
        int midiOffset = size;
        int midiSize;
        if (midiBank == SNDBANK_KEEPHEADER) {
            midiSize = SNDbankheadersize(bank->midibhandle);
        } else {
            midiSize = bank->midibanksizepadded;
        }
        void *memory = allocate(bank, midiOffset + midiSize, bank->totalsize);
        if (!memory) {
            result = SNDERR_MEM;
            goto fail;
        }
        if (memory != bank) {
            Snd::Util::MemCpy(memory, bank, bank->residentsize);
            resident = (AemsDef::ModuleBank *)memory;
            if (sfxBank) {
                SNDbankheadercopy((char *)resident + resident->residentsize, resident->sfxbhandle);
            }
        }
        if (midiBank > 0 && (memory != bank || sfxBank == SNDBANK_KEEPHEADER)) {
            SNDbankheadercopy((char *)memory + midiOffset, resident->midibhandle);
        }
        SNDAEMSI_resolvemodulebank(resident, (AemsDef::FUNCFIXUPHEADER *)((char *)bank + resident->funcfixupoffset),
                                   streamFileName, streamFileOffset);
        return resident->modulebankhandle;
    }

fail:
    if (sfxBank > 0) {
        SNDbankremove(bank->sfxbhandle);
    }
    if (midiBank > 0) {
        SNDbankremove(bank->midibhandle);
    }
    return result;
}
