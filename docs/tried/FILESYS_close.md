# FILESYS_close

GV4E69-rev0, `src/realcore/realfile/filesys.cpp`, 0x803F9CE8.
ProDG 3.9.3 with the existing realcore flags.

- Populating the close request, walking the archive links and then submitting gives 75.42857% in objdiff (35 instructions against 35). The compiler moves the archive-list load after the command stores. The target begins loading the list immediately after reserveop.
- Taking the first archive link before populating the close request gives 100% in objdiff. The initial link resolves to the same device member in both objects.
