#!/usr/bin/env python3
"""Write a copy of objdiff's report whose function names read as C++ for the site's map.

objdiff names each function by its mangled symbol (`Update__7cBatterFf`) and puts the readable
form in `metadata.demangled_name` (`cBatter::Update(float)`). The site's publisher draws `name`.
This copy swaps in the readable name without its parameter list (`cBatter::Update`), and keeps the
parameters only where two functions in one unit would otherwise share a name (overloads, where
`(void)` reads `()`). A
function objdiff could not demangle (an unnamed `fn_<address>`, a C function, a compiler helper)
keeps its symbol. Nothing else changes: matching, literal_check and every count read the original
report, and the map's measures and the `named` count come out the same.

    python3 tools/site_names.py build/<target id>/report.json build/<target id>/site-report.json
"""

import argparse
import json
from collections import Counter


def without_params(name):
    """`cBatter::Update(float) const` -> `cBatter::Update`; the trailing parameter list is the last
    top-level `(...)`, so `operator()` keeps its own parentheses."""
    end = len(name)
    if name.endswith(' const'):
        end -= len(' const')
    if end == 0 or name[end - 1] != ')':
        return name
    depth = 0
    for i in range(end - 1, -1, -1):
        if name[i] == ')':
            depth += 1
        elif name[i] == '(':
            depth -= 1
            if depth == 0:
                return name[:i] if i else name
    return name


def readable(function):
    return (function.get('metadata') or {}).get('demangled_name') or function['name']


def rename_unit(unit):
    functions = unit.get('functions', [])
    short = [without_params(readable(f)) for f in functions]
    seen = Counter(short)
    for function, name in zip(functions, short):
        function['name'] = name if seen[name] == 1 else readable(function).replace('(void)', '()')


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('report')
    parser.add_argument('output')
    args = parser.parse_args()
    with open(args.report) as f:
        report = json.load(f)
    for unit in report.get('units', []):
        rename_unit(unit)
    with open(args.output, 'w') as f:
        json.dump(report, f)


if __name__ == '__main__':
    main()
