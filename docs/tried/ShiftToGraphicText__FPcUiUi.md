# ShiftToGraphicText (GV4E69-rev0)

- The bounded ASCII scan, followed by an in-place copy up to NUL or the input limit, gives 40.000% instruction agreement in the local trial and 84.750000% in objdiff. ProDG keeps the scanning cursor in one register where retail increments two, and schedules the copy indexes differently. The retained source uses one scan cursor because both retail registers advance together.
