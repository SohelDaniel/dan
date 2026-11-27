// The app's window: one web view for the interface, and the stage's own view placed over the element of the page
// that stands for the canvas. The stage keeps drawing as it always has; this file only decides where its view sits.
// Also the chat server, which the app runs as its child and talks to over the stage's stdin and stdout.
#pragma once
#ifdef __cplusplus
extern "C" {
#endif

// Take over the stage's window: the interface underneath, the stage on top (hidden until the page says where).
void shellAttach(void *nsWindow);
void shellLoad(const char *url);

// Where the page put the canvas: the stage view's origin in the window (points, from the bottom-left corner).
// True when it moved since the last call, so the pointer's offset can follow.
int shellCanvas(double *ox, double *oy);

// The window as it is, for checking without eyes on the screen: the interface as a PNG (written a moment
// later; shellSnapshotDone says when) and where the stage's view sits in it, as "x y w h windowW windowH" in
// points from the top-left corner.
void shellSnapshot(const char *pngPath);
int shellSnapshotDone(void);
void shellPlace(char *out, int size);

// Start `node chat/server.mjs --app …` in the current folder. Its lines for the stage arrive on this process's
// stdin, the stage's events and diagnostics go to it from stdout and stderr; its own output goes to `logPath`.
// Returns its pid, or -1.
int shellStartServer(int port, const char *logPath, int mute);
int shellServerAlive(void);
void shellStopServer(void);

#ifdef __cplusplus
}
#endif
