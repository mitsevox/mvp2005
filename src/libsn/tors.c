/* SN ProDG libsn: the empty constructor list that the SDK's __init_cpp walks. The game's own start-up functions
 * stand in GCC's list, __CTOR_LIST__. */

void (*_ctors_data[4])(void) = {0};
