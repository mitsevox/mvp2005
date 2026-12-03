#include "snd/cmn/sndcmn.h"

// Stops the bank's voices and releases its audio memory before clearing the slot.
extern "C" int SNDbankremove(int bankHandle) {
    int i;
    if (bankHandle == -1) {
        for (i = 0; i < sndgs.sso.set.maxbanks; ++i) {
            SNDbankremove(i);
        }
    } else {
        if (SNDBANKI_valid(bankHandle) != 0) {
            return SNDERR_INV_PARAM;
        }
        SNDSYS_entercritical();
        BANKVER5 *bank = sndgs.banklist[bankHandle].phdr;
        for (i = 0; i < sndgs.voicestotal; ++i) {
            CHANPUB *voice = &sndgs.chan[i];
            if (voice->bhandle == bankHandle) {
                SNDstop(voice->handle);
            }
        }
        for (i = 0; i < bank->numpatches; ++i) {
            void *patch = SNDBANKI_getppatch(bank, i);
            if (patch != 0) {
                patch = (char *)patch + 4;
                SNDIPATCHHEADER header;
                int more;
                do {
                    more = SNDI_parsetimbre(&patch, &header);
                    SNDBANKI_userdatacallback(&header, 2);
                } while (more);
            }
        }
        if (sndgs.banklist[bankHandle].pspuram) {
            SNDPLATFORM_memfree(8, (unsigned int)sndgs.banklist[bankHandle].pspuram);
        }
        sndgs.banklist[bankHandle].phdr = 0;
        sndgs.banklist[bankHandle].locked = 0;
        SNDSYS_leavecritical();
    }
    return 0;
}
