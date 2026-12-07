// What the engine asks of the system it runs on, in one place: os_posix.cpp is the Mac's (and Linux's),
// os_win.cpp is Windows'. Nothing here knows raylib, and windows.h is included only in os_win.cpp and the files
// beside it that are Windows' alone (it and raylib give the same names to different things). Every path that
// comes out of here has '/' between its folders, on Windows too: the engine cuts paths at '/'.
#pragma once
#include <cstdio>
#include <string>
#include <vector>

namespace rm::os {

// First thing in main. On Windows the C library rewrites "\n" as "\r\n" in every stream and file it was not told
// is binary: the stage's events, the readback and the voice's recordings all pass through such streams. After
// this they carry bytes as written, as on a Mac.
void init();

std::string exePath();                   // this program's own file: absolute, links followed
std::string real(const std::string &p);  // a path made absolute, links followed; "" when nothing is there
void setEnv(const char *name, const std::string &value);

// stdout handed over line by line, for whoever reads the stage's events from a pipe
void byLine(FILE *f);

// A helper spoken to over its standard input and output (the formula typesetter): argv[0] is looked for on the
// PATH. The helper is given those two pipes and nothing else of ours. False if it did not start.
bool helper(const std::vector<std::string> &argv, FILE *&to, FILE *&from);

// A command that is fed bytes (ffmpeg, a video's frames), run by the system's shell. The pipe is ours alone: a
// helper started later would otherwise inherit its writing end, the command would never see it close, and
// feedDone would wait for ever (a video once took two and a half hours not to be saved).
FILE *feed(const char *command);
int feedDone(FILE *f);

// An installed app, from where its own program lies: the folder it carries the tutor's files in
// (Dan.app/Contents/Resources/home on a Mac, home\ beside Dan.exe on Windows; "" when the program does not lie
// in such a place), the folder its user's things are kept in, and the PATH it gives itself and its server: what
// it carries (`carriedBin`) first, then where Claude Code's own installer puts claude, then what it was started with.
std::string carried(const std::string &exe);
std::string userData();
std::string installedPath(const std::string &carriedBin);

// The files the stage's letters are looked for in, in order: each character comes from the first that has it.
// The system's own fonts; `mono` is for code.
const std::vector<std::string> &fonts();
const std::vector<std::string> &monoFonts();

// How large the stage's letters are. raylib sizes a face by its line's height, so at one font size two files
// draw letters of two sizes. Everything on the stage was laid out by eye with the Mac's files: a capital H of
// Arial Unicode is 35 px tall at 64 px with its top 16 px down, one of Andale Mono 40 px and 11 px. A system
// whose files are others says so here and they are brought to that (loadGlyphs, rm/raymanim.cpp): Windows'
// own Arial, taken as it is, wrote everything a fifth larger than the picture it stands in was drawn for.
// {0, 0}: this system's first file is the measure itself.
struct Capital { float height = 0, top = 0; };
inline constexpr Capital kStageCapital{35, 16}, kStageMonoCapital{40, 11};
Capital capital(bool mono);

} // namespace rm::os
