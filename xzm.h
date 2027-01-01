#ifndef XZM_H_
#define XZM_H_
#include <X11/Xlib.h>
#include <X11/extensions/Xrender.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define MOUSE_WHEEL_UP Button4
#define MOUSE_WHEEL_DOWN Button5

typedef struct {
	double x;
	double y;
} Point;

typedef struct {
	int w;
	int h;
} Size;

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
	double scale;
	Point origin;
} Renderer;
#endif /* XZM_H_ */
