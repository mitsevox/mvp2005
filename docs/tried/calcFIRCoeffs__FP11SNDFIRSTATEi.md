# calcFIRCoeffs (GV4E69-rev0)

Works out the five weights of the FIR filter for a low, high or band pass, with a Hamming window over them.

The committed form has the target's 234 instructions: 85.36% in objdiff and 61.5% in trial.py. The target makes the address of the
middle weight in each case of the switch. GCC makes a part of it before the switch and carries it into the loops, so the saved
registers move by one.

Compiling the file with -fno-gcse did not give the target's code either, so it is not a flag that the file needs.
