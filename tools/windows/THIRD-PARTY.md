# What Dan for Windows carries that others wrote

Dan itself is under the PolyForm Noncommercial License 1.0.0 (`home\LICENSE`). The app also holds these, each
under its own licence:

| what | where in the app | licence | from |
|---|---|---|---|
| raylib 6.0 | linked into `Dan.exe` | zlib/libpng (`licences\raylib.txt`) | https://github.com/raysan5/raylib |
| JSON for Modern C++ (nlohmann) | compiled into `Dan.exe` | MIT (`licences\nlohmann-json.txt`) | https://github.com/nlohmann/json |
| curl 8.23.0 (libcurl) | linked into `Dan.exe` | the curl licence (`licences\curl.txt`) | https://curl.se |
| LLVM's C++ and compiler runtime (libc++, libunwind, compiler-rt) | linked into `Dan.exe` | Apache 2.0 with LLVM exceptions (`licences\llvm.txt`) | https://llvm.org |
| The MinGW-w64 runtime | linked into `Dan.exe` | public domain and the notices in `licences\mingw-w64.txt` | https://www.mingw-w64.org |
| winpthreads | linked into `Dan.exe` | MIT and BSD (`licences\winpthreads.txt`) | https://www.mingw-w64.org |
| The WebView2 loader | `WebView2Loader.dll` | Microsoft's licence for the WebView2 SDK (`licences\webview2.txt`, `licences\webview2-notice.txt`) | https://developer.microsoft.com/microsoft-edge/webview2 |
| Node.js | `bin\node.exe` | MIT, with the licences of what it bundles (`licences\node.txt`) | https://nodejs.org |
| MathJax 3 | `home\tools\tex\node_modules\mathjax-full` | Apache 2.0 (`LICENSE` beside it) | https://github.com/mathjax/MathJax-src |
| mhchemParser | `home\tools\tex\node_modules\mhchemparser` | Apache 2.0 (`LICENSE.txt` beside it) | https://github.com/mhchem/mhchemParser |
| Lucide icons | `home\chat\icons` | ISC (`LICENSE` beside them) | https://lucide.dev |

Not carried: Claude Code (the learner installs it and signs in with their own plan), the voice (Inworld, with the
learner's own key), and Microsoft's WebView2 Runtime, which draws the window and is part of Windows.
