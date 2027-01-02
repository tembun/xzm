#ifndef XZM_H_
#define XZM_H_
#include <X11/Xlib.h>
#include <X11/extensions/Xrender.h>

#define FRAME_USEC 16000 	/* 0.16 sec (60 frames per second) */
#define CAM_SNAP_DIST 0.5	/* Snap camera to target if closer than this */

typedef struct {
	double x;
	double y;
} Point;

typedef struct {
	int w;
	int h;
} Size;

typedef union {
	int i;
} Arg;
typedef struct {
	unsigned int mod;
	KeySym keysym;
	void (*func)(const Arg *arg);
	const Arg arg;
} Key;
typedef struct {
	unsigned int mask;
	unsigned int button;
	void (*func)(const Arg *arg);
	const Arg arg;
} Button;

typedef struct {
	Point base;		/* Where the camera should be when the pointer in the center */
	Point origin;		/* Where the camera actually is right now */
	Point target;		/* Where the camera should go at the moment */
	bool animating;	/* Is currently moving (animating) the camera */
	bool overdrift;	/* Is overdrift enabled */
	double scale;
} Camera;

typedef struct {
	Display *dpl;
	Window root;
	Window win;
	Size win_size;
	Visual *vis;
	Pixmap pixmap;
	GC gc;
	XImage *img;
	Picture win_pic;
	Picture img_pic;
	XRenderPictFormat *pic_format;
	XEvent ev;
	Camera cam;
} Renderer;

void quit(const Arg *arg);
void zoom(const Arg *arg);
void toggle_overdrift(const Arg *arg);
#endif /* XZM_H_ */
