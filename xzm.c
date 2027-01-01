/*
 * xzm -- simple zoomer program for X11.
 */

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/Xrender.h>

#include <err.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>

#include "config.h"
#include "util.h"
#include "xzm.h"

static bool is_quit = false;
static Renderer r;

void
quit(const Arg *arg)
{
	UNUSED(arg);
	is_quit = true;
}

static double
clamp(double value, double min, double max)
{
	return (MAX(min, MIN(value, max)));
}

static void
set_transform(void)
{
	XTransform transform = {{
			{ XDoubleToFixed(1), XDoubleToFixed(0), XDoubleToFixed(r.origin.x) },
			{ XDoubleToFixed(0), XDoubleToFixed(1), XDoubleToFixed(r.origin.y) },
			{ XDoubleToFixed(0), XDoubleToFixed(0), XDoubleToFixed(r.scale) },
		}};
	XRenderSetPictureTransform(r.dpl, r.img_pic, &transform);
}

static void
render(void)
{
	XRenderComposite(r.dpl, PictOpSrc, r.img_pic, None, r.win_pic, 0, 0,
	    0, 0, 0, 0, r.win_size.w, r.win_size.h);
}

static void
clamp_origin(void)
{
	r.origin.x = clamp(r.origin.x, 0, r.win_size.w * (r.scale - 1));
	r.origin.y = clamp(r.origin.y, 0, r.win_size.h * (r.scale - 1));
}
static void
zoom_origin(int x, int y, double ratio)
{
	r.origin.x = ratio * (r.origin.x + x) - x;
	r.origin.y = ratio * (r.origin.y + y) - y;
	clamp_origin();
}

static void
scale_win(int x, int y, double factor)
{
	double old_scale = r.scale;
	double max_scale = 1.0 + XFixedToDouble(INT_MAX) / MAX(r.win_size.w, r.win_size.h);
	r.scale = MAX(1, MIN(max_scale, r.scale * factor));
	double ratio = r.scale / old_scale;
	zoom_origin(x, y, ratio);
	set_transform();
	render();
}
void
zoom(const Arg *arg)
{
	const int dir = arg->i;
	scale_win(r.ev.xbutton.x, r.ev.xbutton.y, exp((double)dir * 0.2));
}


static void
handle_key(KeySym keysym, unsigned int mod)
{
	for (size_t i = 0; i < LEN(keys); i++) {
		if (keys[i].keysym != keysym || keys[i].mod != mod)
			continue;
		keys[i].func(&keys[i].arg);
	}
}
static void
handle_button(unsigned int button, unsigned int mask)
{
	for (size_t i = 0; i < LEN(buttons); i++) {
		if (buttons[i].button != button || buttons[i].mask != mask)
			continue;
		buttons[i].func(&buttons[i].arg);
	}
}
static void
handle_event(XEvent *ev)
{
	switch (ev->type) {
	case KeyPress:
		handle_key(XLookupKeysym(&ev->xkey, 0), ev->xkey.state);
		break;
	case ButtonPress:
		handle_button(ev->xbutton.button, ev->xbutton.state);
		break;
	}
}

static void
main_loop(void)
{
	while (!is_quit) {
		XNextEvent(r.dpl, &r.ev);
		handle_event(&r.ev);
	}
}

static void
init_renderer(void)
{
	r.dpl = XOpenDisplay(NULL);
	if (r.dpl == NULL)
		err(1, "XOpenDisplay()");

	r.root = DefaultRootWindow(r.dpl);
	int scr = DefaultScreen(r.dpl);
	r.win_size.w = DisplayWidth(r.dpl, scr);
	r.win_size.h = DisplayHeight(r.dpl, scr);

	r.vis = DefaultVisual(r.dpl, scr);
	r.img = XGetImage(r.dpl, r.root, 0, 0, r.win_size.w, r.win_size.h,
	    AllPlanes, ZPixmap);
	r.gc = XCreateGC(r.dpl, r.root, 0, NULL);
	r.pixmap = XCreatePixmap(r.dpl, r.root, r.win_size.w, r.win_size.h,
	    DefaultDepth(r.dpl, scr));

	XPutImage(r.dpl, r.pixmap, r.gc, r.img, 0, 0, 0, 0, r.win_size.w,
	    r.win_size.h);

	XSetWindowAttributes set_win_attrs = {
		.background_pixmap = r.pixmap,
		.override_redirect = True,
		.event_mask = KeyPressMask | ButtonPressMask,
	};
	r.win = XCreateWindow(r.dpl, r.root, 0, 0, r.win_size.w, r.win_size.h,
	    0, DefaultDepth(r.dpl, scr), InputOutput, r.vis, CWBackPixmap |
	    CWOverrideRedirect | CWEventMask, &set_win_attrs);

	r.scale = 1;
	r.origin = (Point){ .x = 0, .y = 0 };

	r.pic_format = XRenderFindVisualFormat(r.dpl, r.vis);
	XRenderPictureAttributes pic_attrs = { .subwindow_mode = IncludeInferiors };
	r.win_pic = XRenderCreatePicture(r.dpl, r.win, r.pic_format,
	    CPSubwindowMode, &pic_attrs);
	r.img_pic = XRenderCreatePicture(r.dpl, r.pixmap, r.pic_format,
	    CPSubwindowMode, &pic_attrs);

	set_transform();

	XMapWindow(r.dpl, r.win);
	/* Focus the window right away so that we receive keypress events */
	XSetInputFocus(r.dpl, r.win, RevertToPointerRoot, CurrentTime);
	XSync(r.dpl, False);
}

int
main(void)
{
	init_renderer();
	main_loop();
	return (0);
}
