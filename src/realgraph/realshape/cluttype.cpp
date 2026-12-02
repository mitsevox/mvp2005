// Returns the palette type for a color depth. Zero means unsupported.
extern "C" int SHAPE_cluttype(int depth)
{
    int type = 0;
    switch (depth) {
    case 15:
        type = 50;
        break;
    case 16:
        type = 49;
        break;
    case 18:
    case 24:
        break;
    case 32:
        type = 51;
        break;
    }
    return type;
}
