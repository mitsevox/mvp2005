# cFEFStaffContract::OnEnter (0x804C931C)

GV4E69-rev0, `src/common/frontend/screens/fefstaffcontract.cpp`. ProDG 3.9.3,
`-Os -G0 -ffloat-store -ffast-math`.

- Takes the person and the job and sets the range of the offer. 263 instructions against 263, 99.2%
  alike: two of them change places. For the SetRange call of `mTermList` the target loads 7.0f
  before the address of "%.0f Y"; ours loads the address first.
- The call of `mSalaryList` just before it has the same shape and matches.
- Tried without a change: the format in a local, whole numbers for the bounds, and about 360
  combinations of locals and of their order. With 7.0f in a local: 265 instructions, 97.0% alike
  with ours.
