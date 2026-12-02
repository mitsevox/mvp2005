# cBallActor::FindPlaybackSamples (0x8019155C)

This lookup gives playback the indices and weights for interpolating around
its requested time. The earlier mode-marked sample and the immediately
preceding sample can have different timestamps. On failure, the five outputs
are cleared.

- Named prior timestamps and guarded clamp assignments emitted 118
  instructions against 113 at 73.6% in the instruction trial.
- Named prior timestamps and an assigned clamp value measure 96.04% in
  objdiff. This form keeps the earlier timestamps explicit and always
  writes back the bounded output.
- Reading the sample table directly twice instead of naming each prior
  timestamp reproduced all 113 instructions in a private trial. The four
  uses of the zero float at 0x805CDFE8 still compare against an unresolved
  0x20-byte region that contains seven neighboring floats. The one observed
  float value agrees. Data ownership is open, so this trial was left out and
  the original bytes remain linked.
