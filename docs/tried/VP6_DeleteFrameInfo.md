# VP6_DeleteFrameInfo

Retail GV4E69-rev0, 0x8039F264. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

The separate frees and null assignments match 33 of 34 normalized instructions. Several natural orderings of the owner and view assignments still schedule one view write before the others. Chaining all null stores or chaining a view to its owner changes several stores and did not match. The source keeps the clear assignments grouped by owner and view.

The target objdiff report scores this reconstruction at 99.79412%.
