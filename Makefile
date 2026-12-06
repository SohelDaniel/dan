CXX      ?= clang++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers
RAYLIB   := $(shell pkg-config --cflags --libs raylib)
# -licucore: the system's Unicode data, for the order a line with Hebrew in it is seen in (rm/bidi.cpp)
FRAMEWORKS := -framework CoreVideo -framework IOKit -framework Cocoa -framework GLUT -framework OpenGL -licucore

LIB_SRC := rm/raymanim.cpp rm/bidi.cpp markup/viz/viz.cpp markup/viz/space.cpp
PLACE_SRC := $(wildcard markup/place/*.cpp)
VIZ_SRC := $(wildcard markup/viz/*.cpp)
MK_SRC  := $(PLACE_SRC) markup/placement.cpp markup/annotate.cpp markup/pace.cpp markup/finger.cpp markup/touch.cpp markup/hand.cpp markup/area.cpp markup/controls.cpp markup/camera.cpp markup/fields.cpp markup/trails.cpp markup/binding.cpp markup/expr.cpp markup/script.cpp markup/engine.cpp markup/layout.cpp markup/space.cpp markup/render.cpp markup/tts.cpp markup/stretch.cpp markup/tex.cpp

all: tutor manim_demo

# app/shell.mm is the app's window (a web view beside the stage) and the server it starts: `tutor --app`
tutor: main.cpp app/shell.mm app/shell.h $(LIB_SRC) $(MK_SRC) rm/*.hpp markup/*.hpp markup/place/*.hpp markup/viz/*.hpp
	$(CXX) $(CXXFLAGS) -fobjc-arc main.cpp app/shell.mm $(LIB_SRC) $(MK_SRC) -o $@ $(RAYLIB) $(FRAMEWORKS) -framework WebKit -framework AVFoundation -lcurl

manim_demo: examples/manim_demo.cpp $(LIB_SRC) rm/*.hpp
	$(CXX) $(CXXFLAGS) examples/manim_demo.cpp $(LIB_SRC) -o $@ $(RAYLIB) $(FRAMEWORKS)

check: tutor
	@for f in scripts/*.dan chat/examples/*.dan chat/idioms/*.dan; do printf "%-36s " $$f; ./tutor $$f --check > /dev/null 2>&1 && echo ok || echo FAIL; done
	@node tests/toolbox.mjs

# the placement module on its own: no raylib on the include path, so it can't depend on the engine
TEST_FLAGS := -std=c++20 -O1 -g -Wall -Wextra -Wno-unused-parameter -Ithird_party
tests/test_place: tests/test_place.cpp $(PLACE_SRC) markup/place/*.hpp
	$(CXX) $(TEST_FLAGS) tests/test_place.cpp $(PLACE_SRC) -o $@

# the camera / field / trail maths, likewise without raylib
tests/test_viz: tests/test_viz.cpp $(VIZ_SRC) markup/viz/*.hpp markup/expr.cpp markup/expr.hpp
	$(CXX) $(TEST_FLAGS) tests/test_viz.cpp $(VIZ_SRC) markup/expr.cpp -o $@

tests/test_script: tests/test_script.cpp markup/script.cpp markup/script.hpp markup/expr.cpp markup/expr.hpp
	$(CXX) $(TEST_FLAGS) tests/test_script.cpp markup/script.cpp markup/expr.cpp -o $@

# the speed button's sound, without raylib
tests/test_stretch: tests/test_stretch.cpp markup/stretch.cpp markup/stretch.hpp
	$(CXX) $(TEST_FLAGS) tests/test_stretch.cpp markup/stretch.cpp -o $@

# the order a line with Hebrew in it is seen in, held against the Mac's own text engine (Core Text): no raylib
tests/test_bidi: tests/test_bidi.cpp rm/bidi.cpp rm/bidi.hpp
	$(CXX) $(TEST_FLAGS) tests/test_bidi.cpp rm/bidi.cpp -o $@ -licucore -framework CoreText -framework CoreFoundation

tests/test_engine: tests/test_engine.cpp $(LIB_SRC) $(MK_SRC) rm/*.hpp markup/*.hpp markup/place/*.hpp markup/viz/*.hpp
	$(CXX) $(TEST_FLAGS) tests/test_engine.cpp $(LIB_SRC) $(MK_SRC) -o $@ $(RAYLIB) $(FRAMEWORKS) -lcurl

test: tests/test_place tests/test_viz tests/test_script tests/test_stretch tests/test_bidi tests/test_engine
	./tests/test_place
	./tests/test_viz
	./tests/test_script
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
	node tests/opening.mjs
	node tests/hear.mjs
	node tests/update.mjs
	/bin/bash tests/install.sh
	node tests/claude-session.mjs
	node tests/usage.mjs
	node tests/chats.mjs
	node tests/look.mjs
	python3 tools/palette/check.py themes/*.theme

tests/bench_place: tests/bench_place.cpp $(PLACE_SRC) markup/place/*.hpp
	$(CXX) -std=c++20 -O2 -Ithird_party tests/bench_place.cpp $(PLACE_SRC) -o $@

bench: tests/bench_place
	./tests/bench_place

tests/test_fonts: tests/test_fonts.cpp $(LIB_SRC) rm/*.hpp
	$(CXX) $(CXXFLAGS) tests/test_fonts.cpp $(LIB_SRC) -o $@ $(RAYLIB) $(FRAMEWORKS)

test-fonts: tests/test_fonts
	./tests/test_fonts

# layout regression over every script and exemplar (node tests/golden.mjs --save re-baselines)
golden: tutor
	node tests/golden.mjs
	node tests/golden.mjs --placer old

# streamed (chunked --stdin) playback ends exactly like whole-script playback
append: tutor
	./tests/append.sh

# packages from npm, each fetched once: MathJax for formulas (needed); the tools for other Claude chats (an
# extra: `tutor mcp install` fetches them too)
tex: tools/tex/node_modules
mcp: chat/mcp/node_modules

%/node_modules: %/package.json
	cd $* && npm install --no-audit --no-fund

clean:
	rm -f tutor manim_demo tests/test_place tests/test_viz tests/test_script tests/test_stretch tests/test_bidi tests/test_engine tests/test_fonts tests/bench_place

.PHONY: all check clean tex notes mcp test test-fonts golden bench append
