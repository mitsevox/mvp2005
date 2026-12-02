# cBallActor::SavePose (GV4E69-rev0)

After the base pose writes its payload, this slot appends the holder,
the second player reference and the scene-time threshold result to the
stream. When the model has no pose, it returns 0 without appending.

- Advancing the output pointer after each word gives 28 instructions
  against 29, 80.7% alike in `trial.py`.
- Indexing all three words from the payload start also gives 28
  instructions, 84.2% alike (89.034% in objdiff).
- A result initialized to 0 and a positive-body branch with mixed pointer
  and indexed stores gives 70.2%.

Retail materializes a pointer immediately after the first word and uses
that subaddress in the stores and stream update. The indexed form keeps
the stream layout and final position explicit.
