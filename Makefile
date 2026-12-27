CXX      ?= clang++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers

# What is one system's alone. OS_SRC is rm/os.hpp for this system, BIDI_SRC the Unicode data rm/bidi.cpp reads,
# WINDOW the app's window, X what a program's name ends in.
ifeq ($(OS),Windows_NT)
# Windows, in MSYS2's CLANG64 environment (clang and libc++, the Mac's compiler family). raylib 6.0 and Node are
# where tools/windows/setup.ps1 put them. -static: the program carries its C++ library, so it needs no MSYS2 DLL.
X        := .exe
# M_PI and its kin: Windows' <cmath> gives them only when asked
DEFS     := -D_USE_MATH_DEFINES
ifeq ($(origin CXX),default)
CXX      := clang++
endif
DEPS     ?= /c/dan/deps
RAYLIB   := -I$(DEPS)/raylib/include $(DEPS)/raylib/lib/libraylib.a -lopengl32 -lgdi32 -lwinmm
FRAMEWORKS := -lole32 -lshell32 -luuid -static
OS_SRC   := rm/os_win.cpp
BIDI_SRC := rm/bidi.cpp rm/icu_win.cpp
BIDI_LIBS :=
# The app's window: the page in WebView2 (Windows' own web view; its header and loader are Microsoft's SDK, where
# setup.ps1 put them), the stage's window inside. The loader is a DLL that lies beside the program.
WEBVIEW  := $(DEPS)/webview2/build/native
WINDOW   := -isystem $(WEBVIEW)/include app/shell_win.cpp app/dan.res
WINDOW_LIBS := -lshlwapi -ldwmapi -lshcore
LOADER   := WebView2Loader.dll
# libcurl as setup.ps1 built it (HTTPS over Windows' own TLS, nothing else), named by its file so that no other
# can be taken for it: MSYS2's own would link in libraries under the LGPL. The Windows libraries are the ones its
# libcurl.pc lists.
CURL     := -DCURL_STATICLIB -I$(DEPS)/curl/include $(DEPS)/curl/lib/libcurl.a -lsecur32 -lbcrypt -ladvapi32 -lcrypt32 -lws2_32 -liphlpapi
INSTALL_TEST := powershell -NoProfile -ExecutionPolicy Bypass -File tests/install.ps1
PALETTE_TEST := @echo "skip  tools/palette/check.py: the themes are one set of files, checked on the Mac"
else
RAYLIB   := $(shell pkg-config --cflags --libs raylib)
# -licucore: the system's Unicode data, for the order a line with Hebrew in it is seen in (rm/bidi.cpp)
FRAMEWORKS := -framework CoreVideo -framework IOKit -framework Cocoa -framework GLUT -framework OpenGL -licucore
OS_SRC   := rm/os_posix.cpp
BIDI_SRC := rm/bidi.cpp
BIDI_LIBS := -licucore -framework CoreText -framework CoreFoundation
WINDOW   := -fobjc-arc app/shell.mm
WINDOW_LIBS := -framework WebKit -framework AVFoundation
CURL     := -lcurl
INSTALL_TEST := /bin/bash tests/install.sh
PALETTE_TEST := python3 tools/palette/check.py themes/*.theme
endif

LIB_SRC := rm/raymanim.cpp $(OS_SRC) $(BIDI_SRC) markup/viz/viz.cpp markup/viz/space.cpp
PLACE_SRC := $(wildcard markup/place/*.cpp)
VIZ_SRC := $(wildcard markup/viz/*.cpp)
MK_SRC  := $(PLACE_SRC) markup/placement.cpp markup/annotate.cpp markup/pace.cpp markup/finger.cpp markup/touch.cpp markup/hand.cpp markup/board.cpp markup/relate.cpp markup/trace.cpp markup/ahead.cpp markup/area.cpp markup/controls.cpp markup/camera.cpp markup/fields.cpp markup/trails.cpp markup/binding.cpp markup/expr.cpp markup/calc.cpp markup/script.cpp markup/engine.cpp markup/layout.cpp markup/space.cpp markup/render.cpp markup/tts.cpp markup/stretch.cpp markup/tex.cpp

all: tutor$X manim_demo$X $(LOADER)

WebView2Loader.dll: $(WEBVIEW)/x64/WebView2Loader.dll
	cp $< $@

# app/shell.mm (the Mac) and app/shell_win.cpp (Windows) are the app's window, a web view with the stage in it,
# and the server it starts: `tutor --app`
tutor$X: main.cpp $(filter app/%,$(WINDOW)) app/shell.h $(LIB_SRC) $(MK_SRC) rm/*.hpp markup/*.hpp markup/place/*.hpp markup/viz/*.hpp
	$(CXX) $(DEFS) $(CXXFLAGS) main.cpp $(WINDOW) $(LIB_SRC) $(MK_SRC) -o $@ $(RAYLIB) $(FRAMEWORKS) $(WINDOW_LIBS) $(CURL)

ifeq ($(OS),Windows_NT)
# The app as a release packs it: the same program, as a Windows app proper. Opened from the Start menu, a console
# program brings a black window with it; this one has no console (and so no standard streams: rm/os_win.cpp).
Dan.exe: tutor.exe
	$(CXX) $(DEFS) $(CXXFLAGS) main.cpp $(WINDOW) $(LIB_SRC) $(MK_SRC) -o $@ $(RAYLIB) $(FRAMEWORKS) $(WINDOW_LIBS) $(CURL) -mwindows
endif

manim_demo$X: examples/manim_demo.cpp $(LIB_SRC) rm/*.hpp
	$(CXX) $(DEFS) $(CXXFLAGS) examples/manim_demo.cpp $(LIB_SRC) -o $@ $(RAYLIB) $(FRAMEWORKS)

# Windows: what the program says of itself to the system (UTF-8 for its paths), as a resource linked into it
app/dan.res: app/dan.rc app/dan.manifest app/dan.ico
	windres $< -O coff -o $@

check: tutor$X
	@for f in scripts/*.dan chat/examples/*.dan chat/idioms/*.dan; do printf "%-36s " $$f; ./tutor $$f --check > /dev/null 2>&1 && echo ok || echo FAIL; done
	@node tests/toolbox.mjs

# the placement module on its own: no raylib on the include path, so it can't depend on the engine
TEST_FLAGS := -std=c++20 -O1 -g -Wall -Wextra -Wno-unused-parameter -Ithird_party
# doctest's own code, a file by itself: on Windows it brings windows.h, which must not meet raylib or the engine
DOCTEST := tests/doctest_main.cpp
tests/test_place$X: tests/test_place.cpp $(DOCTEST) $(PLACE_SRC) markup/place/*.hpp
	$(CXX) $(DEFS) $(TEST_FLAGS) tests/test_place.cpp $(DOCTEST) $(PLACE_SRC) -o $@

# the camera / field / trail maths, likewise without raylib
tests/test_viz$X: tests/test_viz.cpp $(DOCTEST) $(VIZ_SRC) markup/viz/*.hpp markup/expr.cpp markup/expr.hpp markup/calc.cpp markup/calc.hpp
	$(CXX) $(DEFS) $(TEST_FLAGS) tests/test_viz.cpp $(DOCTEST) $(VIZ_SRC) markup/expr.cpp markup/calc.cpp -o $@

tests/test_script$X: tests/test_script.cpp $(DOCTEST) markup/script.cpp markup/script.hpp markup/expr.cpp markup/expr.hpp markup/calc.cpp markup/calc.hpp
	$(CXX) $(DEFS) $(TEST_FLAGS) tests/test_script.cpp $(DOCTEST) markup/script.cpp markup/expr.cpp markup/calc.cpp -o $@

# what the stage works out by itself (whole numbers, chance, draws, sums and roots, `each`), without raylib
tests/test_calc$X: tests/test_calc.cpp $(DOCTEST) markup/calc.cpp markup/calc.hpp markup/expr.cpp markup/expr.hpp markup/script.cpp markup/script.hpp
	$(CXX) $(DEFS) $(TEST_FLAGS) tests/test_calc.cpp $(DOCTEST) markup/calc.cpp markup/expr.cpp markup/script.cpp -o $@

# the speed button's sound, without raylib
tests/test_stretch$X: tests/test_stretch.cpp $(DOCTEST) markup/stretch.cpp markup/stretch.hpp
	$(CXX) $(DEFS) $(TEST_FLAGS) tests/test_stretch.cpp $(DOCTEST) markup/stretch.cpp -o $@

# the order a line with Hebrew in it is seen in, held against the Mac's own text engine (Core Text): no raylib
tests/test_bidi$X: tests/test_bidi.cpp $(DOCTEST) $(BIDI_SRC) rm/bidi.hpp
	$(CXX) $(DEFS) $(TEST_FLAGS) tests/test_bidi.cpp $(DOCTEST) $(BIDI_SRC) -o $@ $(BIDI_LIBS)

tests/test_engine$X: tests/test_engine.cpp $(DOCTEST) $(LIB_SRC) $(MK_SRC) rm/*.hpp markup/*.hpp markup/place/*.hpp markup/viz/*.hpp
	$(CXX) $(DEFS) $(TEST_FLAGS) tests/test_engine.cpp $(DOCTEST) $(LIB_SRC) $(MK_SRC) -o $@ $(RAYLIB) $(FRAMEWORKS) $(CURL)

UNIT := tests/test_place$X tests/test_viz$X tests/test_script$X tests/test_calc$X tests/test_stretch$X tests/test_bidi$X tests/test_engine$X
# the engine's own tests, with nothing of the server's: what a new system has to pass first
unit: $(UNIT)
	./tests/test_place
	./tests/test_viz
	./tests/test_script
	./tests/test_calc
	./tests/test_stretch
	./tests/test_bidi
	./tests/test_engine

test: $(UNIT)
	./tests/test_place
	./tests/test_viz
	./tests/test_script
	./tests/test_calc
	./tests/test_stretch
	./tests/test_bidi
	./tests/test_engine
	node tests/compute.mjs
	node tests/beats.mjs
	node tests/courses.mjs
	node tests/talk.mjs
	node tests/player.mjs
	node tests/aside.mjs
	node tests/cards.mjs
	node tests/ahead.mjs
	node tests/lessons.mjs
	node tests/board.mjs
	node tests/tex-terms.mjs
	node tests/transitions.mjs
	node tests/features.mjs
	node tests/opening.mjs
	node tests/starters.mjs
	node tests/hear.mjs
	node tests/update.mjs
	node tests/downloads.mjs
	node tests/count.mjs
	$(INSTALL_TEST)
	node tests/claude-session.mjs
	node tests/usage.mjs
	node tests/chats.mjs
	node tests/look.mjs
	node tests/lesson.mjs
	$(PALETTE_TEST)

tests/bench_place$X: tests/bench_place.cpp $(PLACE_SRC) markup/place/*.hpp
	$(CXX) $(DEFS) -std=c++20 -O2 -Ithird_party tests/bench_place.cpp $(PLACE_SRC) -o $@

bench: tests/bench_place$X
	./tests/bench_place

tests/test_fonts$X: tests/test_fonts.cpp $(LIB_SRC) rm/*.hpp
	$(CXX) $(DEFS) $(CXXFLAGS) tests/test_fonts.cpp $(LIB_SRC) -o $@ $(RAYLIB) $(FRAMEWORKS)

test-fonts: tests/test_fonts$X
	./tests/test_fonts

# layout regression over every script and exemplar (node tests/golden.mjs --save re-baselines)
golden: tutor$X
	node tests/golden.mjs
	node tests/golden.mjs --placer old

# what happens between the layout report's looks: brief collisions, names stood on, things the layout moved
# (node tests/transitions-scripts.mjs --save re-baselines)
transitions: tutor$X
	node tests/transitions-scripts.mjs

# streamed (chunked --stdin) playback ends exactly like whole-script playback
append: tutor$X
	./tests/append.sh

# packages from npm, each fetched once: MathJax for formulas (needed); the tools for other Claude chats (an
# extra: `tutor mcp install` fetches them too)
tex: tools/tex/node_modules
mcp: chat/mcp/node_modules

%/node_modules: %/package.json
	cd $* && npm install --no-audit --no-fund

clean:
	rm -f tutor$X manim_demo$X $(UNIT) tests/test_fonts$X tests/bench_place$X app/dan.res $(LOADER)

.PHONY: all check clean tex mcp test unit test-fonts golden transitions bench append
