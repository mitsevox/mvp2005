# FnDeltaQFast::EvalSQTMask

GV4E69-rev0, 0x803C0B98, 0x7E4 bytes. It is EvalSQT for the bones of a mask only. 505 instructions of 505, 99.6% alike, with the same one difference: the test for a new start goes to cr7 in the target and to cr0 in ours. The forms tried are on EvalSQT's page (EvalSQT__Q28EAGLAnim12FnDeltaQFastfPfPCQ28EAGLAnim8BoneMask.md); here GetBinMask with a signed 1 gives 504 instructions, 88.8%, with an int result the same code as now, and with an int result and a signed constant 505, 99.4%.
