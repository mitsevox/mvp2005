# GetPoseState

Target GV4E69-rev0, 0x801973F4–0x801974C4. GetSamplePair fills the two
poses and returns the fraction between them. An ordered fraction at or
above one half selects the later pose. All other values select the
earlier pose.

The retained source measures 97.69231% in the ai_all object report.

- A literal threshold compiles to 51 instructions against 52. The
  generated less-than dispatch selects the later pose for unordered comparisons.
- A local const float threshold preserves the ordered dispatch and compiles
  to 53 instructions. The threshold receives an additional stack slot.
- A local static const float threshold produces all 52 instructions and a
  matching report entry. The literal checker reports a disagreement beyond
  the read float because the retail label at 0x805CE334 spans a 0x3C-byte
  region. The four bytes loaded by this function hold 0.5 in both builds.
  The surrounding data ownership remains open.
