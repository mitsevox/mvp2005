# Encoded record checksum verification

GV4E69-rev0, 0x801702A4. The check compares each segment's computed checksum with the stored checksum. It then replaces slot zero's result using the metadata payload after the four-word checksum table.

The direct indexed loop with the existing byte comparison emits the target's 54 instructions and scores **95.6111%** in objdiff. The compiler keeps the status array base in a saved register and schedules its setup before the first checksum call. Retail computes the base after comparing the current checksum and saves one fewer register. The final metadata check and both checksum call targets agree. The original body remains linked.
