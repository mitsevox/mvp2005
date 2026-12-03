# parsechunks

GV4E69-rev0, `src/realcore/realfile/stream.cpp`, 0x803FD010.
ProDG 3.9.3 with the existing RealCore flags.

- Reading the little-endian header, limiting the parser to bytes already in the ring and handling cancellation under the stream mutex reaches 96.84325% in objdiff. The current C agrees on the filter, end-tag, cancellation and tap-update paths. The target uses different load and store scheduling in the header rewrites and buffered byte update.
