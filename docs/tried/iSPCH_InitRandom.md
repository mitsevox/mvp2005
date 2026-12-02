# iSPCH_InitRandom at 0x80394F24

GV4E69-rev0, spchrand.c. The reset and advance loops scored 59.81818% in objdiff. ProDG advances a row pointer during the fixed reset, then uses a decrementing loop count while warming up the generator. The target scales an integer index for the reset and compares the advancing warm-up index with the limit.
