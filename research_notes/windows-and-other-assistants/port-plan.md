# Dan on Windows: the plan

Written 2026-12-07, before any code. One codebase; the Mac stays the reference and nothing a Mac user sees
changes. What is Windows' alone goes behind a seam, in files of its own. Sources read for this plan are named
where they are used; what was only found by search is marked so.

## 1. What is the Mac's alone today

Read from the code (branch `tutor-app`, commit e8c57e4). The engine is about 19,000 lines; the list below is all
of it that asks the system for something.

| where | what it asks | on Windows |
|---|---|---|
| `app/shell.mm` behind `app/shell.h` (C interface, 25 functions) | the app's window: web view, the stage's view over the page, menus, the microphone, the server as a child | `app/shell_win.cpp`: the same interface over Win32 and WebView2 |
| `main.cpp` | `setenv`, `chdir`, `signal(SIGPIPE/SIGTERM)`, `read(0)`, the installed app's layout (`Contents/MacOS`, `Contents/Resources/home`), `~/Library/Application Support/Dan`, a `:`-separated `PATH`, App Nap, waking the display | `rm/os.hpp`: `setEnv`, `enter`, the installed layout, the data folder, the path separator; signals only where they exist |
| `markup/tex.cpp` | the typesetter (`node tools/tex/tex2paths.mjs`) as a child with two pipes: `pipe`, `posix_spawnp`, `fdopen` | `os::helper(argv, to, from)`: `CreateProcessW` with inherited pipe handles, as `FILE*` through `_open_osfhandle` |
| `rm/raymanim.cpp` | `exePath` (`_NSGetExecutablePath`, `realpath`), `ownHome` (`stat`, `realpath`), the recorder (`popen` to ffmpeg, close-on-exec), four font paths | `os::exePath` (`GetModuleFileNameW`), `std::filesystem`, `_popen(…, "wb")`, Windows' font files |
| `markup/tts.cpp` | libcurl (one streaming POST), `mkdir` | libcurl from MSYS2 to begin with; before a package, WinHTTP behind the same call (no DLLs to carry) |
| `rm/bidi.cpp` | five ICU calls (`u_charDirection`, `u_getIntPropertyValue`, `u_getBidiPairedBracket`, `u_charMirror`, `u_charType`) from the Mac's `libicucore` | Windows' own `icu.dll` (part of Windows since 10 version 1903: Microsoft's page "International Components for Unicode (ICU)"), found at run time |
| `markup/engine.cpp`, `tts.cpp`, `tex.cpp` | `stat`, `mkdir` | `std::filesystem` (already used in main.cpp) |
| `chat/compute.mjs` | python blocks: `/usr/bin/which`, `sandbox-exec`, at import | off on Windows (0 of 155 real answers ever had one); the module must load without them |
| `chat/server.mjs` | `open` (browser, Finder), `lsof` and `ps` (who holds the port), `~/Movies`, descriptors 3 to 5 in the app | `explorer`/`start`, `netstat -ano`, `~/Videos`; the app's pipes: stage 5 |
| `chat/claude.mjs` | `~/Library/Application Support/Tutor/claude`, the install line | `%LOCALAPPDATA%`, `irm https://claude.ai/install.ps1 \| iex` (Claude Code's setup page: Windows 10 1809+, x64 or ARM64, Git optional) |
| `install.sh` (bash), `tools/release.sh` (zsh) | the install line, the package | `install.ps1` and a Windows half of the release tool (stage 6) |
| `Makefile` | frameworks, `pkg-config raylib`, `-fobjc-arc` | an `ifeq ($(OS),Windows_NT)` half |

Three things that are not calls but would bite:

- **Text mode.** Windows' C library turns `\n` into `\r\n` on every stream and file not opened as binary. The
  stage's events, the readback and the voice's cached recordings all go through such streams. One call at start
  (`_set_fmode(_O_BINARY)`, `_setmode` on the three standard streams) gives the whole process the Mac's behaviour.
- **Names that are not ASCII.** A Windows user's folder can be in Hebrew. The program's manifest asks for UTF-8
  as its code page (`activeCodePage`, Windows 10 1903+), so every narrow path, argument and environment variable
  is UTF-8 as on the Mac, with no change to the engine's code.
- **`windows.h` and raylib define the same names** (`Rectangle`, `CloseWindow`, `DrawText`, `ShowCursor`). Win32
  code lives only in files that never include raylib (`rm/os_win.cpp`, `app/shell_win.cpp`), the way
  `app/shell.mm` already keeps AppKit apart.

## 2. Decisions, and why

- **Compiler: MSYS2's CLANG64** (clang, lld, libc++, the UCRT). The Mac builds with clang and libc++; the layout
  leans on the standard library's own behaviour in places a test would not name (the order `std::sort` leaves
  equal things in, how an unordered map is walked), so the same library is the way to the same layout. MSYS2
  also brings bash and make, so the Makefile and the shell tests run as they are. (MSYS2's "Environments" page;
  its CI page for the unattended install: the self-extracting `msys2-base-x86_64-latest.sfx.exe`, then
  `pacman --noconfirm -Syuu` twice.)
- **x64, not Arm.** Friends' PCs are x64. The test machine here is Windows 11 for Arm in Parallels, which runs
  x64 programs by emulation: slower, the same code. An Arm build is a later extra.
- **raylib 6.0, as on the Mac** (`raylib-6.0_win64_mingw-w64.zip` from raylib's own release, pinned by SHA-256;
  built from the 6.0 source with the same compiler if that archive does not link). Both systems move to 6.2
  together, later.
- **Node 24.23.0, as in the Mac app** (`node-v24.23.0-win-x64.zip` from nodejs.org, pinned by its SHASUMS).
- **Fonts: Windows' own Arial first**, then Segoe UI and Segoe UI Symbol for what Arial lacks; code in
  Consolas. **Letters are one size on every system** (`os::Capital`, rm/os.hpp). raylib sizes a face by the
  height of its line, so at one font size two files draw letters of two sizes: Windows' Arial at "64 px" has a
  capital H 42 px tall where the Mac's Arial Unicode has one of 35 (measured with raylib's own `LoadFontData`
  on both). The engine already scaled a later file to the first file's capital H; on Windows the first file
  is scaled too, to the Mac's capital (35 px tall, its top 16 px down; code 40 and 11). **Measured after
  that**: Windows reports the Mac's layout numbers to the digit on all 54 scripts with both placers, against
  the Mac's own baseline, so there is one set of golden baselines and not one a system. Frames laid beside
  the Mac's differ in a few hundred pixels of a million (letter shapes: Arial against Arial Unicode). The
  Mac's own frames are byte for byte what they were. One font carried in the app on every system would make
  the shapes the same too; it changes the Mac's typeface and is the user's to look at: not part of this work.
- **Python blocks: off on Windows** for now. No sandbox like `sandbox-exec`, and no lesson has used one.
- **The Mac is not refactored for symmetry.** A Mac path is touched only where the seam has to pass through it,
  and every such change runs the Mac's whole regression set before it is committed.

## 3. How the work is done from the Mac

Claude Code stays on the Mac. Windows runs in Parallels (a snapshot was taken before anything was installed:
"before Dan for Windows (2026-12-07)"). `prlctl exec` runs a command inside it as the machine's own account,
which cannot read the Mac's shared folders, so files travel as a tar stream through that same command:

- `tools/windows/vm.sh setup` installs the build tools (`tools/windows/setup.ps1`: MSYS2, clang, raylib, Node,
  each from its own release and pinned by SHA-256);
- `tools/windows/vm.sh sync` sends what git tracks and what is new into `C:\dan\src`;
- `tools/windows/vm.sh sh '…'` runs a bash line there in the CLANG64 environment;
- `tools/windows/vm.sh desk '…'` runs it as whoever is signed in at the Windows desktop: what opens a window;
- `tools/windows/vm.sh get DIR FILE…` brings files back.

Nothing is built over a shared folder (a Mac and a Windows build would write over each other). A command run
as the machine's own account has no desktop: a window needs someone signed in to Windows.

## 4. Stages

Each ends with its own check, and with the Mac's regressions run again whenever a shared file changed.

1. **The engine compiles and runs without a window.** `rm/os.*`, a stand-in for the app's window (gone since
   stage 5), the Makefile's Windows half, the manifest. Done when: the unit tests pass on Windows (`test_place`, `test_viz`, `test_script`,
   `test_stretch`, `test_bidi`, `test_engine`), `make check` is clean over every script, `make append` shows
   only the Mac's four known differences, and the golden scores are compared with the Mac's row by row.
2. **A window.** The stage opens, draws and writes frames (`--snapshot`); a frame is laid beside the Mac's.
   A window larger than the screen's room (raylib 6.0's fault, section 6 of the handoff) gets its guard here.
3. **The server.** `node chat/server.mjs` on Windows with the stage as its child and the page in a browser: a
   whole lesson over the stand-in for Claude (`tests/fake-claude.mjs`), formulas typeset, covers drawn
   (`tests/lesson.mjs`, which runs on the Mac too). The node test suites run on Windows. The page says
   PowerShell and "this PC" where it says Terminal and "this Mac" (`pageFor`, chat/system.mjs).
4. **The voice.** Sound through Windows' audio, and the constant that says how late the device plays
   (`kOutputLatency`) measured there, not taken from the Mac.
5. **One window.** `app/shell_win.cpp`: WebView2 for the page (part of Windows 11; version 155 is in the test
   machine), the stage's window as a child over the page's canvas, the server as a child. The microphone is
   the page's own recorder there.
6. **The package and the line.** A folder that stands by itself (Dan.exe, the tutor's files, Node), a zip on
   the release, `install.ps1` behind one PowerShell line that installs and updates, as the Mac's does. No
   signing at first: Smart App Control, where it is on, will refuse it, so this is a beta for testers.
7. **Later, each its own decision:** a signed build or the Store; GitHub's Windows machines running the
   windowless tests on every push; an Arm build; python blocks; Save video.

## 5. What cannot be known from here

- How it looks and feels on a real PC: graphics drivers, sound, a real pointer. A friend is the first to see.
- Smart App Control on a friend's PC (it is off in the test machine).
- A real answer from Claude on Windows: needs a Claude sign-in inside Windows, which is the user's to do.

## 6. Found on the way

What the plan did not know, each met by a test or a first run.

- **A window larger than the screen is placed two thousand million points away on Windows too** (raylib 6.0
  centres with an unsigned subtraction). macOS ends the process; Windows keeps it, with a window nobody can
  see: the 1280 by 830 stage on a 1366 by 768 laptop. `openWindow` (main.cpp) puts such a window back at the
  screen's corner.
- **Windows gives a program at most 32,767 characters of arguments**, and the tutor's prompt is about 104,000:
  the first start of the server there ended with `spawn ENAMETOOLONG`. On Windows the prompt is handed to
  Claude Code as a file (`--append-system-prompt-file`; `promptFile`, chat/claude.mjs). The flag is not in
  `claude --help` (2.1.331) but is honoured: tried on the Mac with an 80,000-character prompt.
- **A script cannot stand on the PATH under the name `claude`** on Windows, so the tests' stand-in for Claude
  Code is named through `TUTOR_CLAUDE` (a program and its first arguments; `tests/stand-in.mjs`).
- **A process without a console cannot be asked to stop** (no SIGTERM): Node's `kill()` ends it at once, and
  the server's own tidy-up, which stops the stage, does not run. A test stops the server and its children
  with `taskkill /T`; the app's window will hold its children in a Job Object that ends them with it.
- **Python blocks are off, and the tutor is not told of them** on Windows: the prompt's section on them is
  left out there (`buildSystem`, chat/system-prompt.mjs). The Mac's prompt is the same text as before.
- **In PowerShell a program named in quotes runs only after `&`**: the set-up's sign-in line is written so
  (`signInLine`, chat/claude.mjs), also for a user folder with a space in its name.
- **The voice, as far as a machine with no ears can say** (stage 4; a probe that plays one sentence through the
  real device at volume zero and holds the recording's clock against the wall's). Inworld answers over libcurl
  and Windows' own TLS (the first request 2.8 s cold, then 1.05 s and 0.73 s; the Mac 0.69 s); miniaudio opens
  WASAPI with the same format and period (1440 frames) as the Mac's Core Audio; at speeds 1, 1.5 and 2 a
  sentence plays out within a quarter of a second of its length; the disk cache reads back whole. One oddity:
  the first sentence after the device opens runs 66 to 80 ms ahead of the wall over its first three seconds,
  later sentences do not, and the Mac never does: taken to be the test machine's virtual sound device, not
  shown. `kOutputLatency` is left at the Mac's 64 ms: what a real PC's speakers add is not known, and nobody
  has heard it.
- **WebView2 with this compiler** (stage 5). Microsoft's SDK is a NuGet package (a zip; `setup.ps1` fetches
  1.0.4370.26, pinned by SHA-256): one header and a loader, `WebView2Loader.dll`, which lies beside the
  program. The header compiles with clang; what is missing is Microsoft's own glue: the callback templates
  (WRL) and `__uuidof` for these interfaces. So each callback is a small class of ours, told its interface's
  id as text (`Answer` in app/shell_win.cpp; the ids are read from the header and were checked against it).
- **The window is three windows.** A window of ours holds the page (WebView2) and, as a child over the page's
  canvas, the window raylib opened (opened hidden, re-parented: `shellOwnWindow`). The page is the Mac's page,
  untouched: a few lines run before it give it `window.webkit.messageHandlers` over WebView2's own channel.
  There is no `mic` handler among them, so the page records a spoken question itself, as in a browser.
  Windows cuts a top-level window to the screen, so a test's size (`TUTOR_APP_SIZE`) is read by the shell.
- **A hidden web view does not lay itself out** (Chromium stops for a window nobody can see): a test run asks
  it to all the same (`WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS`, set only then). For a picture of the window
  as Windows composes it, stage over page, a run can be shown to the system and to nobody else
  (`TUTOR_APP_CLOAK`: `window.bmp` beside the usual files).
- **The server's descriptors 3, 4 and 5 are handed over the way Node's own C library reads them**
  (`lpReserved2` of `CreateProcess`: a count, a byte of flags each, a handle each), with only those handles
  inherited, and the server in a Job Object that ends with the app. A server with no window cannot be asked
  to stop (above): the app stops talking instead, the server leaves when the stage's events end (it always
  did: `stage.stdout.on('end')`), and what is left after three seconds ends with the job.
- **Who opens console windows** (measured in the test machine by listing visible windows). A server started
  with a console that has no window (`CREATE_NO_WINDOW`, as the app starts it) passes that console on: no
  window opens for Claude Code or anything else it starts. A server with no console at all (started
  detached) gets a Windows Terminal window for each program it starts, unless told `windowsHide`. Every
  start goes through chat/system.mjs, which says so (one program is started to be seen: the stage beside a
  browser, whose window would otherwise stay hidden, since GLFW shows a window as its program was started).
- **A program with no console has no standard streams** (`Dan.exe`, linked as a Windows app proper so that no
  black window opens with it): `_fileno(stdout)` is -2 and a write fails. `rm::os::init` gives each stream
  nowhere to go, and the engine reads its lines from `fileno(stdin)`, never from descriptor 0 by number.
- **Opened twice, Windows starts a second app**, whose server would take the port from the first
  (`shellAlreadyOpen`: a named mutex for the port; the first one's window comes forward).
- **Not seen** (stage 5): a display scale other than 100% (most laptops are 125 or 150%; the test machine is
  at 100%); the window dragged or resized by a hand (Windows runs its own loop meanwhile, and the stage
  stands still for it, as in any GLFW program); a wheel or a pinch over the stage; the microphone.

