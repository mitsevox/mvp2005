// bigfilesizes.h: keeps track of how much the front end's .big archives hold, a development check
// against a memory limit. Names are ours (evidence.tsv).
#ifndef BIGFILESIZES_H
#define BIGFILESIZES_H

// The archives that count. The first is measured on the disc by its path, the others in memory.
enum eFrontendBigFile {
    BIGFILE_FRONTEND, // frontend\frontend.big
    BIGFILE_FEONLY,   // frontend/feonly.big
    BIGFILE_SHARED,   // frontend/shared.big
    BIGFILE_UNK3,     // unknown: no caller passes it
};

void MeasureBigFile(void* archive, int which);
void CheckBigFileLimit();
const char* GetBigFileSizeText();

#endif
