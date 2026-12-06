# What Dan.app carries that others wrote

Dan itself is under the PolyForm Noncommercial License 1.0.0 (`Resources/home/LICENSE`). The app also holds these,
each under its own licence:

| what | where in the app | licence | from |
|---|---|---|---|
| raylib 6.0 | linked into `MacOS/Dan` | zlib/libpng | https://github.com/raysan5/raylib |
| JSON for Modern C++ (nlohmann) | compiled into `MacOS/Dan` | MIT | https://github.com/nlohmann/json |
| Node.js | `Resources/bin/node` | MIT, with the licences of what it bundles in `Resources/NODE-LICENSE` | https://nodejs.org |
| Python 3 (python-build-standalone) | `Resources/python` | PSF License, with the licences of what it bundles in `Resources/python/lib/python3.*/LICENSE.txt` | https://github.com/astral-sh/python-build-standalone |
| MathJax 3 | `Resources/home/tools/tex/node_modules/mathjax-full` | Apache 2.0 (`LICENSE` beside it) | https://github.com/mathjax/MathJax-src |
| mhchemParser | `Resources/home/tools/tex/node_modules/mhchemparser` | Apache 2.0 (`LICENSE.txt` beside it) | https://github.com/mhchem/mhchemParser |
| Lucide icons | `Resources/home/chat/icons` | ISC (`LICENSE` beside them) | https://lucide.dev |

Not carried: Claude Code (the learner installs it and signs in with their own plan) and the voice (Inworld, with
the learner's own key).
