/* In progress. The host installs its speech callbacks through this table. */
typedef struct SPCHHostCallbacks SPCHHostCallbacks;

extern SPCHHostCallbacks lbl_806243E8;

/* Returns the callback table for the host to populate before speech starts. */
SPCHHostCallbacks *SPCH_GetHostCallbacks(void) {
    return &lbl_806243E8;
}
