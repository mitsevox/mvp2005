# `HasCachedFieldingDistance__17cFielderAIPrivate`

GV4E69-rev0, ProDG 3.9.3, existing fielder profile.

| Form | Trial instruction similarity |
| --- | ---: |
| Early return when the ball state or cache flag fails, then return the comparison | 59.5% |
| Return true from the innermost branch and false afterward | 72.2% |
| Set and then clear the result in the valid-cache arm | 70.3% |
| Return the initialized false result from the negative-distance guard | 76.9% |

The measured unit scores the retained initialized-result body at 87.22%.
Retail branches on the negative comparison before writing true. The
retained source instead emits a condition-register extraction after the
float comparison.
