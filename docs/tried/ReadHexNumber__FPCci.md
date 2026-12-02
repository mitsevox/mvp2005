# ReadHexNumber (GV4E69-rev0)

- Selecting the limit with a conditional expression and adding the digit before subtracting its ASCII base gave 45.000% instruction agreement in the local trial. ProDG keeps the cursor in a different register and emits the digit addition before the subtraction.
- The retained form chooses the default limit first and adds the digit value to the accumulator. It gives 61.667% instruction agreement in the local trial and 97.083336% in objdiff. The loop order and extents agree, but ProDG interchanges the accumulator and character registers and allocates the adjusted accumulator to a different register in the three digit cases.
