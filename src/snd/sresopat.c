// Both SN maps place patch resolution in sresopat.o. The following split remains provisional.
#include "snd/cmn/sndcmn.h"

int SNDPLATFORM_asyncresolvetimbre(SNDIPATCHHEADER *pph, char *pdata, int *pfirstoffset);
void SNDBANKI_userdatacallback(SNDIPATCHHEADER *pph, int type);

// Resolves the patch's timbres for the requested playback device and publishes their user data.
int SNDBANKI_asyncresolvepatch(int playloc, TAGGEDPATCH *ptp, char *pdata, int *pfirstoffset) {
    void *timbre = &ptp->hdrsize;
    SNDIPATCHHEADER header;
    int more;
    do {
        more = SNDI_parsetimbre(&timbre, &header);
        if (header.rendermode & playloc) {
            SNDPLATFORM_asyncresolvetimbre(&header, pdata, pfirstoffset);
            SNDBANKI_userdatacallback(&header, 0);
        }
    } while (more);
    return 0;
}
