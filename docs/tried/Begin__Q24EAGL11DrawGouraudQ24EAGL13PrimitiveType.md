# DrawGouraud::Begin

GV4E69-rev0, ProDG 3.9.3 with `-O3 -G0`.

- Passing the incoming primitive type to the draw array after assigning the queue's state scored 89.90826%. ProDG scheduled a comparison across the preceding flush.
- Passing the selected queue primitive to both state setters reached 97.98165%, with only placement of the inlined switch's zero-overlap initialization left.
- Computing the switch result in a local before storing it reached 98.8991% in the raw comparison of Begin but reduced the standalone DrawArray method from 98.375% to 91.5% and dropped a target reload in the inlined path. The existing shared switch remains.
