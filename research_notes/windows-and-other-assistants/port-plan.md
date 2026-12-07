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
- A real answer from Claude on Windows. Claude Code was found installed in the test machine, and said it was
  signed in (`claude auth status --json`: `loggedIn`, the one thing read). One question asked through the
  packed app got no answer: "Failed to authenticate: OAuth session expired and could not be refreshed", and
  since then Claude Code there says nobody is signed in. Dan took it as it should (the question failed in
  words, the set-up window's condition was met), except that the words for a sign-in that has run out were
  Claude Code's own: they are now Dan's, with what to paste (`NO_SIGN_IN`, chat/claude.mjs; a test). A
  sign-in in that machine is the user's to do; after it this is a two-minute test.
- The publish path with Windows' files in it (`windows_files` in tools/release.sh): it can only be run by
  publishing. Its choice of files was tried over a stand-in for `gh`.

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

### Stage 6: the package and the line

- **What a release carries, for both systems.** The Mac's three files as before (`Dan-V-macos-arm64.tar.gz`,
  `latest.txt`, `install.sh`) and Windows' three beside them (`Dan-V-windows-x64.zip`, `latest-windows.txt`,
  `install.ps1`). Each installer reads its own list and fetches `download/v<version>/<file>`, so neither can
  be handed the other's app. **A Mac release never waits for Windows**: when no Windows package of that very
  version and commit lies ready, `publish` carries the previous release's `latest-windows.txt` and
  `install.ps1` forward as they were (they name the older zip, which is still there under its own tag), and
  says so in its last line. A Windows package is taken only when its `commit` file is the commit being
  released, its zip has the checksum its list says, and its `install.ps1` is the repository's
  (`windows_files`, tools/release.sh; seven cases tried over a stand-in for `gh`).
- **The app as a folder** (`pack`, tools/windows/release.sh): `Dan\Dan.exe`, `WebView2Loader.dll`,
  `bin\node.exe`, `home\…` laid out as in the repository, `THIRD-PARTY.md` and `licences\`. 102 MB as an app,
  39 MB to download (Node is nine tenths of it). No Python (python blocks are off). It is installed to
  `%LOCALAPPDATA%\Programs\Dan` with a Start menu entry, needs no administrator, and keeps what a learner
  makes in `%LOCALAPPDATA%\Dan`, where an update never reaches.
- **libcurl is built here, small** (`setup.ps1`: curl 8.23.0 from curl.se, pinned by SHA-256, configured for
  HTTPS over Windows' own TLS and nothing else). MSYS2's ready-made libcurl, linked statically, brings in
  libidn2, libunistring and libiconv, which are under the LGPL or GPL: not something to weld into one
  program file. Ours needs only Windows' own libraries, is 1.1 MB, and speaks HTTP and HTTPS. **It is named
  by its file in the Makefile**: MSYS2 sets `PKG_CONFIG_PATH`, which is searched before `PKG_CONFIG_LIBDIR`,
  so asking pkg-config for "libcurl" answered with MSYS2's flags while ours lay ready. MSYS2's own libcurl
  packages were then taken out of the test machine, so a wrong link fails instead of passing. Configure and
  libtool take about a quarter of an hour under emulation; once.
- **`Dan.exe` asks for nothing but Windows** (`try` reads its imports: GDI32, USER32, KERNEL32, SHELL32,
  SHLWAPI, ole32, dwmapi, WINMM, WS2_32, Secur32, bcrypt, CRYPT32, IPHLPAPI, ADVAPI32 and the universal C
  runtime). 6.1 MB. Its icon is the Mac's picture as an `.ico` (`tools/windows/make-ico.py`, run on a Mac,
  the result committed: eight sizes, the largest as PNG).
- **A pasted line must never say `exit`.** `irm … | iex` runs the script in the friend's own PowerShell: an
  `exit` closes their window with the message in it. So `install.ps1` is one function called on its last
  lines, which hands its answer back as a number; only when run as a file (a test) is that number the exit
  code. The site's short file refuses an installer that is cut short (it must hold the function and end on
  the line that calls it) before running a line of it.
- **An option nobody defined was taken in silence.** A script's `param()` without `[CmdletBinding()]` puts
  an unknown word into `$args` and carries on: `-Chek` installed. Both files now say which options there
  are and change nothing (a test for each way in).
- **Windows renames no folder while a program runs from inside it, and Node outlives Dan by two seconds.**
  The installer closed an open Dan and then failed: "the old Dan could not be moved out of the way". The
  server Dan starts is `bin\node.exe` in that same folder, and it leaves after the app (measured: Dan gone
  0.3 s after its window is asked to close, everything it started after 2.0 s). The installer now closes
  and waits for everything that runs from the folder (`Running`, by path), and tries a rename again for
  five seconds (`Renamed`). Found by the real run with a real package, not by the test's stand-in, which
  had no child; the stand-in now starts one (`--stay child`), and that case fails on the installer as it
  was.
- **Three things a test of this has to know about Windows.** A folder renamed into a name just freed is
  given the old folder's creation time ("tunneling"), so "was it replaced" is asked of a mark file inside,
  never of a date. A variable set to `''` in PowerShell is removed, so "no WebView2" is said to the
  installer as `DAN_WEBVIEW=none`. And under MSYS2 `cmd` and `powershell` on the PATH are MSYS2's own
  scripts: both are named by their Windows paths.
- **A scratch profile is `USERPROFILE`, and `LOCALAPPDATA` alone moves nothing.** The folders Windows hands
  a program (local and roaming app data, Programs, the Start menu) follow the process's `USERPROFILE`; the
  profile folder itself does not (taken from how it behaves: Windows keeps those folders as
  `%USERPROFILE%\…` and fills the variable in). So `try`, and the real installer run by hand, work in a
  profile made by pointing `USERPROFILE` at a scratch folder (with `APPDATA` and `LOCALAPPDATA`, which
  PowerShell and Node read as they are), and `claude` is still looked for in the real one. A run that set
  only `LOCALAPPDATA` kept its files in the signed-in user's real `%LOCALAPPDATA%\Dan` (a folder that run
  made, and that was removed after it). An installed app that is to keep its files elsewhere for a test,
  with the real profile's Claude Code, is told `TUTOR_DATA`: it takes that over its own choice (main.cpp).
- **`try` on Windows** (tools/windows/release.sh; 21 lines, as the Mac's): the packed app copied into an
  empty profile and started with nothing but Windows' own variables: its version (from a checkout too), no
  library but Windows', a 64-bit program with no console, no notes or tests in it, nothing of a learner's,
  every licence the list names, the looks from any folder, a formula, every example and opening, a python
  block refused in words, the prompt built, and a hidden first start (the page says the version, installed,
  the learner's folder; the stage hears a pointer's move while the page has the keyboard; the server stops
  with the app; nothing written into the app or outside the profile).
- **The real installer over real packages** (two versions built from this tree, in a scratch profile,
  through the site's short file): `-Check` on a PC without Dan; an install in 8 s; the Start menu entry
  pointing at the app; pasted again, "already the newest"; a hidden first start of the installed app;
  `-Check` naming the newer version; an update in 7 s with the learner's folder byte for byte as it was
  (186 files); an open Dan closed and replaced; `-Remove`, which leaves the lessons. `tests/install.ps1`
  holds the same over a made-up release and a stand-in for the app: 42 checks.
- **A sync also takes away.** The copy in the machine only ever gained files, and the package takes whole
  folders (`chat/*.mjs`, the themes, the examples, the openings, the icons): a file deleted in the checkout
  would have been packed all the same. `sync` keeps the list of what it sent, and removes from the copy what
  the next list no longer has (`.synced` in `C:\dan\src`). A failing build or `try` ends `vm.sh package`
  before any file is brought back (a command's exit code comes through `prlctl exec`: checked).
- **The first whole run of `vm.sh package` brought nothing back.** It built and tried the package (21 of 21)
  and then `prlctl exec` ended with 255 while handing the files over, its words dropped by `get`. Parallels
  now and then refuses a command (about once in twenty, seen since stage 1); `fed` asks again, `get` did
  not. It does now, keeps the stream in a file until it is whole, and says why when it fails. The second
  run: the 39.9 MB zip on the Mac with the checksum its list names, the commit it was built from beside
  it, and `windows_files` taking the three for that version and commit, refusing them for another commit,
  and leaving a release for the Mac alone. That is as far as it can be tried without publishing.
- **A probe's hang that is not the engine's.** With raylib 6.0 on Windows a program that has played the voice
  never leaves if it closes the sound device before the voice's object is gone. The engine's own order
  (the voice first, then the device) leaves at once, also after a real request to Inworld. Left in the
  notes because the next probe will be written the wrong way round again.
- **Not seen** (stage 6): any PC but the test machine; Smart App Control switched on (the app is unsigned:
  where it is on, Windows will refuse it, and nothing here can say with which words); "Dan is opening" at
  the installer's end (every run was told not to open it); a download from GitHub (every run read a folder
  laid out as GitHub's); the publish path.

### After the stages: the display's scale, and the first release (2026-12-07)

- **Most laptops run Windows at 125 or 150%, and the stage was only right at 100.** At 125% the app's own test
  failed first for a reason of its own: its pointer was posted in the stage's units, where a real move
  carries the screen's pixels (`shellPointerAt` now multiplies). The real fault showed when the scale was
  changed while Dan was open: the page (WebView2) and the stage (GLFW) both follow the screen's scale, while
  a window's own idea of it (`GetDpiForWindow`) is not kept up for a hidden window, nor for the stage's child
  window after a change. The stage was placed half as large again, or two thirds the size. The window now
  asks the screen (`screenScale`: `GetDpiForMonitor`, hence `-lshcore`). Checked at 125% and 150% from the
  start (the app's test 6 of 6 at each; a lesson's picture composed and read by eye at 125%) and with the
  scale changed while open in both directions, hidden and cloaked. Never under a real hand.
- **The scale can be set for a test without the Settings app**: `SystemParametersInfo` with
  `SPI_SETLOGICALDPIOVERRIDE` (0x009F; the value is a step relative to the scale Windows recommends;
  0x009E reads it). It is a setting of whoever is signed in: ask first and put it back.
- **A timing check fails when the Mac is busy.** `try`'s "main thread is not held up" (worst wait under
  60 ms) read 68.8 ms while the Mac built and tried its own package at the same moment, and 6.5 ms alone.
  The two packages are built one after the other.
- **The website serves `install.ps1` as `application/octet-stream`** (GitHub Pages goes by the file's
  ending), and `irm … | iex` takes it as text: tried in Windows PowerShell 5.1. Claude Code's own install
  line, Deno's and Oh My Posh's are served the same way.
- **Release 1.1.0 was the first with both systems**: six files, the publish path run for the first time.
  The real line from the real website into a scratch profile: 16 s to install, "already the newest" when
  pasted again. In a scratch profile no Start menu entry can be made, and the installer says so.
- **Still not seen**: any PC but the test machine; Smart App Control switched on; a hand on the window; a
  real answer from Claude on Windows (Claude Code there was signed out).
