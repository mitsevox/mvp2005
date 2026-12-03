// This checksum follows RealSystem's CRC-16 routine. Its original object is unresolved.
extern unsigned int lbl_8062E720[256];

// Seeds a CRC-32 with the first four bytes in big-endian order. Short buffers return zero.
unsigned int MEM_crc32(const void* buffer, int length) {
    const unsigned char* bytes = (const unsigned char*)buffer;
    if (length < 4) {
        return 0;
    }

    unsigned int crc = (unsigned int)*bytes++ << 24;
    crc |= (unsigned int)*bytes++ << 16;
    crc |= (unsigned int)*bytes++ << 8;
    crc = ~(crc | *bytes++);

    length -= 4;
    for (int i = 0; i < length; ++i) {
        crc = ((crc << 8) | *bytes++) ^ lbl_8062E720[crc >> 24];
    }
    return ~crc;
}
