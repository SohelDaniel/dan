// doctest's own code and its main(), compiled by itself and linked into every test program. On Windows that code
// brings windows.h, whose names (near and far as empty words, Rectangle, CloseWindow) must never meet the
// engine's or raylib's in one file.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest/doctest.h"
