/* FIFA and UEFA place the wrapper in sptick.o. The following routine at 0x80395864 has unresolved ownership. */
extern int (*lbl_806243F0)(int);

/* Speech timing uses the installed clock when one is available. */
int SPCHEXT_gettick(void) {
    if (lbl_806243F0) {
        return lbl_806243F0(0);
    }
    return 0;
}
