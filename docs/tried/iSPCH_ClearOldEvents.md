# iSPCH_ClearOldEvents at 0x80392884

GV4E69-rev0, spchevnt.c. The typed queue loop scored 58.857143% in objdiff. The compiler maintains an advancing event pointer and compares the ticks in separate branches. The target indexes the event and tick bases each iteration and carries the tick equality in a separate condition-register field.
