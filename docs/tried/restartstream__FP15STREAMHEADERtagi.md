# restartstream

GV4E69-rev0, `src/realcore/realfile/stream.cpp`, 0x803FD5F8.
ProDG 3.9.3 with the existing RealCore flags.

- Recovering request retirement, wrapping the unparsed bytes, and dispatching the next file or memory read reaches 93.8673% in objdiff. Sharing the count of bytes at the beginning of the ring combines the target's separate file- and memory-backed space tests and removes a repeated check of the request kind. The wrap marker's byte stores also schedule differently.
