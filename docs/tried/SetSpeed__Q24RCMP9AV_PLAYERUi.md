# Clock speed change

Target `GV4E69-rev0`, `SetSpeed__Q24RCMP9AV_PLAYERUi` at `0x8038DF3C`. The retained form scores 36.809525% in objdiff with the existing ProDG 3.9.3 object profile.

- The retained source calls the recovered timer update before setting the new rate. The target has the elapsed-tick arithmetic inline and writes the new speed before its last-tick pair. The call form retains the capped rate and the same audio and clock effects.
