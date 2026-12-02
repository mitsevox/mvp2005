# cBallActor::ResetPrediction (GV4E69-rev0)

Sets the prediction clock to zero, detaches the holder and clears the
observed flag bits and reset fields. This is called before the main
launch setup at 0x8018A28C.

- A shared constant local for zero adds a store and expands the stack
  frame (64.6% alike in `trial.py`).
- Individual assignments with float literals use 32 instructions against
  32 and restore the frame size (90.6% alike, 86.938% in objdiff).
- Moving the second clock clear ahead of the flag mask still gives 90.6%.
  Grouping all word and float zero assignments gives 78.1%.
- Starting the post-detach assignments with +0x4DC and +0x37C changes the
  schedule again (84.4%).

The remaining differences are in the scheduling of four field stores.
