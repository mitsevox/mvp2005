#ifndef REALCORE_REALSYSTEM_SYNCTASK_H
#define REALCORE_REALSYSTEM_SYNCTASK_H

// The retail task table uses 16-byte records, with one callback and three words.
struct SYNCTASK {
    int (*task)(int, int);
    int interval;
    int due;
    int running;
};

extern "C" int SYNCTASK_run(void* context);

#endif
