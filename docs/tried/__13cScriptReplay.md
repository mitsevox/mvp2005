# Replay command constructor

Target `0x80154CCC` in the script unity object. The constructor initializes the spline and clears five settings. Playback speed at `+0x14` is supplied by registration and has no constructor store.

| Source form | ProDG instruction comparison |
| --- | --- |
| Clear the settings in member order in the body | 92.6% |
| Use a member-order initializer list | 66.7% |
| Clear the seek, event-use, and spline-use flags together | 96.3% |
| Clear the seek settings before the spline-use flag | 85.2% |
| Clear the event and offset before the flags | 92.6% |

The implementation keeps the grouped flag assignments. The clear order still differs from retail.
