/* FIFA and UEFA place the database entry point in spchrslv.o. */
extern int fn_80395150(char *data, unsigned int channel);
extern void fn_803958FC(void *data);

/* Binds the packed event database and registers its CSIS event callbacks. */
int SPCH_AddEventDB(char *data, unsigned int channel) {
    int result = 0;
    if (channel < 8) {
        result = fn_80395150(data, channel);
        fn_803958FC(data);
    }
    return result;
}
