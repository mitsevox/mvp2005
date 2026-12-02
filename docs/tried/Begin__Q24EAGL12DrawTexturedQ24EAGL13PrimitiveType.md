# DrawTextured::Begin

GV4E69-rev0, ProDG 3.9.3 with `-O3 -G0`.

- The incoming primitive argument form reached 89.90826% and scheduled a switch comparison ahead of the flush. Using the selected queue primitive for both state setters reached 97.98165%.
- The shared switch with a local overlap reached 98.8991% in the raw comparison but reduced standalone DrawArray::SetPrimitiveType from 98.375% to 91.5%. The remaining difference in the retained method is the same zero-overlap initialization as in DrawGouraud::Begin.
