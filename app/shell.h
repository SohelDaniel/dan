// The app's window: one web view for the interface, and the stage's own view placed over the element of the page
// that stands for the canvas. The stage keeps drawing as it always has; this file only decides where its view sits.
// Also the chat server, which the app runs as its child and talks to over the stage's stdin and stdout.
#pragma once
#ifdef __cplusplus
extern "C" {
#endif

// A window on a screen with less free room than the window needs (a 13-inch MacBook with the Dock showing leaves
// about 1440 by 805 points; the stage's window is 1280 by 830, the app's 1490 by 922). raylib 6.0 centres a new
// window in the screen's room with unsigned arithmetic (6.2 has the casts): when the window is the larger, the
// place it works out is two thousand million points away. macOS ends the app for that when the window is hidden
// (every cover, every picture of the stage, every saved video), and a window that shows lands in a corner of the
// screen. Between shellRoomAtLeast and shellRoomAsItIs every screen says it has at least that much room, so the
// window lies at the room's top left, as it did with raylib 5. Call them around InitWindow, never apart.
void shellRoomAtLeast(int w, int h);
void shellRoomAsItIs(void);
// The free room of the screen a new window opens on (the one with the menu bar), in points from the screen's top
// left: all 0 when there is no screen.
void shellScreenRoom(int *x, int *y, int *w, int *h);

// Whether the app's window is one this file makes itself, with the stage's window put inside it (Windows): the
// stage's window is then opened hidden, and is first seen in its place. On the Mac the stage's window is the
// app's window, and the page is put into it.
int shellOwnWindow(void);
// Whether this app is already open on this port. If so its window has been brought forward, and this process
// has nothing to do. (macOS does this itself for an app opened twice; Windows starts a second, whose server
// would take the port from the first.) Asked before any window is opened.
int shellAlreadyOpen(int port);

// Take over the stage's window: the interface underneath, the stage on top (hidden until the page says where).
void shellAttach(void *nsWindow);
void shellLoad(const char *url);
// What the window says while it has no page from the server: that it is starting, or why it cannot. A window of
// this app is never left blank: a blank window tells its owner nothing.
void shellNotice(const char *title, const char *detail);

// Where the page put the canvas: the stage view's origin in the window (points, from the bottom-left corner).
// True when it moved since the last call, so the pointer's offset can follow.
int shellCanvas(double *ox, double *oy);

// The window as it is, for checking without eyes on the screen: the interface as a PNG (written a moment
// later; shellSnapshotDone says when) and where the stage's view sits in it, as "x y w h windowW windowH" in
// points from the top-left corner.
void shellSnapshot(const char *pngPath);
int shellSnapshotDone(void);
void shellPlace(char *out, int size);

// Run a line of JavaScript in the page and keep what it returns as text (shellEvalResult, "" until it has run):
// how the page is asked about itself, or clicked, when nobody can see or touch the window.
void shellEval(const char *js);
const char *shellEvalResult(void);

// What GLFW does not pass on from the trackpad and the keyboard, for the stage's closer look: a pinch over this
// window since the last call (0.1: a tenth bigger), and whether a key that makes the wheel zoom is held (Command
// or Control). shellGestures starts the listening, for the app's window and for the stage's own alike.
void shellGestures(void *nsWindow);
double shellPinch(void);
int shellZoomKey(void);

// Who has the keyboard: "page" or "stage". In the app it is the page's (the question box, the player's keys). A
// click on the stage makes the stage's view the one that gets the keys, as a click on any view does, so the
// window hands the keyboard back between frames (shellWait): what was typed after a click on the picture used
// to open a typing bar on the stage itself. shellStageClicked does to the window what a real click on the stage
// does, for a test's hand.
const char *shellKeyboard(void);
void shellStageClicked(void);

// The pointer moved to a place of the stage's view (from its top left), told to the window the way the system
// tells it: a mouse-moved event in its queue. For a test's hand that has to arrive as a real pointer does (a
// hidden window has no pointer over it); the stage then reads the place as it reads any pointer's.
void shellPointerAt(void *nsWindow, double x, double y);

// The pause between two frames of the stage, spent serving the window: keys, clicks and the page's repaints are
// handled the moment they arrive. (Sleeping through it made the interface wait for the stage's next frame twice
// per keystroke: 62 ms a round trip, measured, against about 1.)
void shellWait(double seconds);

// How long the interface waits for this process: twenty round trips from the page to the window's code and back,
// started now; shellPumpResult gives "median worst" in milliseconds once they are done ("" until then). Typing in
// the page feels exactly this slow, since every key and every repaint makes the same trip.
void shellPumpTest(void);
const char *shellPumpResult(void);

// Start `node SCRIPT --app …` (the chat server) in the current folder. Its lines for the stage arrive on this process's
// stdin, the stage's events and diagnostics go to it from stdout and stderr; its own output is added to `logPath`
// (after a line saying when it started). Returns its pid, or -1: shellServerError then says why.
int shellStartServer(int port, const char *logPath, int mute, const char *script); // script: the server's own file
const char *shellServerError(void);
int shellServerAlive(void);
void shellStopServer(void);

#ifdef __cplusplus
}
#endif
