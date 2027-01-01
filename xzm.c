/*
 * xzm -- simple zoomer program for X11.
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/extensions/Xrender.h>

#include <err.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>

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

static double
clamp(double value, double min, double max)
{
	return (MAX(min, MIN(value, max)));
}

static void
set_transform(Renderer *r)
{
	XTransform transform = {{
			{ XDoubleToFixed(1), XDoubleToFixed(0), XDoubleToFixed(r->origin.x) },
			{ XDoubleToFixed(0), XDoubleToFixed(1), XDoubleToFixed(r->origin.y) },
			{ XDoubleToFixed(0), XDoubleToFixed(0), XDoubleToFixed(r->scale) },
		}};
	XRenderSetPictureTransform(r->dpl, r->img_pic, &transform);
}

static void
render(Renderer *r)
{
	XRenderComposite(r->dpl, PictOpSrc, r->img_pic, None, r->win_pic, 0, 0,
	    0, 0, 0, 0, r->win_size.w, r->win_size.h);
}

static void
clamp_origin(Renderer *r)
{
	r->origin.x = clamp(r->origin.x, 0, r->win_size.w * (r->scale - 1));
	r->origin.y = clamp(r->origin.y, 0, r->win_size.h * (r->scale - 1));
}
static void
zoom_origin(Renderer *r, int x, int y, double ratio)
{
	r->origin.x = ratio * (r->origin.x + x) - x;
	r->origin.y = ratio * (r->origin.y + y) - y;
	clamp_origin(r);
}

static void
scale_win(Renderer *r, int x, int y, double factor)
{
	double old_scale = r->scale;
	double max_scale = 1.0 + XFixedToDouble(INT_MAX) / MAX(r->win_size.w, r->win_size.h);
	r->scale = MAX(1, MIN(max_scale, r->scale * factor));
	double ratio = r->scale / old_scale;
	zoom_origin(r, x, y, ratio);
	set_transform(r);
	render(r);
}

static void
main_loop(Renderer *r)
{
	bool quit = false;
	XEvent ev;

	while (!quit) {
		XNextEvent(r->dpl, &ev);
		switch (ev.type) {
		case KeyPress:
			switch (XLookupKeysym(&ev.xkey, 0)) {
			case XK_q:
				quit = true;
				break;
			}
			break;
		case ButtonPress:
			switch (ev.xbutton.button) {
			case MOUSE_WHEEL_UP:
				scale_win(r, ev.xbutton.x, ev.xbutton.y, exp(0.2));
				break;
			case MOUSE_WHEEL_DOWN:
				scale_win(r, ev.xbutton.x, ev.xbutton.y, exp(-0.2));
				break;
			}
			break;
		}
		XAllowEvents(r->dpl, SyncPointer, CurrentTime);
	}
}

void
init_renderer(Renderer *r)
{
	r->dpl = XOpenDisplay(NULL);
	if (r->dpl == NULL)
		err(1, "XOpenDisplay()");

	r->root = DefaultRootWindow(r->dpl);
	int scr = DefaultScreen(r->dpl);
	r->win_size.w = DisplayWidth(r->dpl, scr);
	r->win_size.h = DisplayHeight(r->dpl, scr);

	r->vis = DefaultVisual(r->dpl, scr);
	r->img = XGetImage(r->dpl, r->root, 0, 0, r->win_size.w, r->win_size.h,
	    AllPlanes, ZPixmap);
	r->gc = XCreateGC(r->dpl, r->root, 0, NULL);
	r->pixmap = XCreatePixmap(r->dpl, r->root, r->win_size.w, r->win_size.h,
	    DefaultDepth(r->dpl, scr));

	XPutImage(r->dpl, r->pixmap, r->gc, r->img, 0, 0, 0, 0, r->win_size.w,
	    r->win_size.h);

	XSetWindowAttributes set_win_attrs = {
		.background_pixmap = r->pixmap,
		.override_redirect = True,
		.event_mask = KeyPressMask,
	};
	r->win = XCreateWindow(r->dpl, r->root, 0, 0, r->win_size.w, r->win_size.h,
	    0, DefaultDepth(r->dpl, scr), InputOutput, r->vis, CWBackPixmap |
	    CWOverrideRedirect | CWEventMask, &set_win_attrs);

	r->scale = 1;
	r->origin = (Point){ .x = 0, .y = 0 };

	r->pic_format = XRenderFindVisualFormat(r->dpl, r->vis);
	XRenderPictureAttributes pic_attrs = { .subwindow_mode = IncludeInferiors };
	r->win_pic = XRenderCreatePicture(r->dpl, r->win, r->pic_format,
	    CPSubwindowMode, &pic_attrs);
	r->img_pic = XRenderCreatePicture(r->dpl, r->pixmap, r->pic_format,
	    CPSubwindowMode, &pic_attrs);

	set_transform(r);

	XGrabButton(r->dpl, AnyButton, AnyModifier, r->root, False, ButtonPressMask,
	    GrabModeSync, GrabModeAsync, None, None);
	XMapWindow(r->dpl, r->win);
	/* Focus the window right away so that we receive keypress events */
	XSetInputFocus(r->dpl, r->win, RevertToPointerRoot, CurrentTime);
	XSync(r->dpl, False);
}

int
main(void)
{
	Renderer r;
	init_renderer(&r);
	main_loop(&r);
	return (0);
}
