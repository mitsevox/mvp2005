# EAGL::EAGLFont::createfont (GV4E69-rev0)

- Keeping only the texture allocation pointer through the indexed path emitted 170 instructions against 171, with 64.5% instruction similarity in the scratch trial. ProDG deferred both GX object address calculations, whereas the target retains the palette object address across the texture call.
- Taking the palette object address before initialization emitted 171 instructions. Moving the state-array declaration, grouping the zero state values, and using separate inverse-dimension locals produced 58.5% to 67.8% similarity in those 171-instruction trials.
- Initializing the two atlas scale factors together before clearing the atlas offsets gives 71.3% instruction similarity and 97.327484% in objdiff. The state and font pointers still get interchanged saved registers, and the float stores are scheduled differently. All three compiled GX format tables equal the retail bytes.
