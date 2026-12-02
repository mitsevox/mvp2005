// Tests whether a shape record is itself a color lookup table.
extern "C" int SHAPE_isclut(int type)
{
    int isClut = 0;
    switch (type) {
    case 32:
    case 33:
    case 34:
    case 36:
    case 41:
    case 42:
    case 44:
    case 45:
    case 46:
    case 48:
    case 49:
    case 50:
    case 51:
    case 56:
        isClut = 1;
        break;
    }
    return isClut;
}
