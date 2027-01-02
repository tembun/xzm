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
#include <unistd.h>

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

static void
set_transform(void)
{
	XTransform transform = {{
			{ XDoubleToFixed(1), XDoubleToFixed(0), XDoubleToFixed(r.cam.origin.x) },
			{ XDoubleToFixed(0), XDoubleToFixed(1), XDoubleToFixed(r.cam.origin.y) },
			{ XDoubleToFixed(0), XDoubleToFixed(0), XDoubleToFixed(r.cam.scale) },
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
transform_and_render(void)
{
	set_transform();
	render();
}

static void
init_cam(void)
{
	r.cam = (Camera){
		.base = (Point){ .x = 0, .y = 0 },
		.origin = (Point){ .x = 0, .y = 0 },
		.target = (Point){ .x = 0, .y = 0 },
		.animating = false,
		.overdrift = is_overdrift_init,
		.panning_pos = (Point){ .x = PANNING_POS_UNSET, .y = PANNING_POS_UNSET },
		.scale = 1,
	};
}
static void
clamp_cam_pos(Point *pos)
{
	set_pos(pos, clamp(pos->x, 0, r.win_size.w * (r.cam.scale - 1)),
	    clamp(pos->y, 0, r.win_size.h * (r.cam.scale - 1)));
}

static void
animate_cam_step(void)
{
	if (!r.cam.animating)
		return;
	Point *origin = &r.cam.origin;
	Point *target = &r.cam.target;
	double dist_x = target->x - origin->x;
	double dist_y = target->y - origin->y;
	if (fabs(dist_x) <= CAM_SNAP_DIST)
		origin->x = target->x;
	else
		origin->x += dist_x * cam_speed;
	if (fabs(dist_y) <= CAM_SNAP_DIST)
		origin->y = target->y;
	else
		origin->y += dist_y * cam_speed;
	if (origin->x == target->x && origin->y == target->y)
		r.cam.animating = false;
	transform_and_render();
}
/* v is either x or y; size is either width or height */
static double
get_shift(int v, int size, double scale)
{
	double n = ((double)v / size) * 2.0 - 1.0;
	double n_abs = fabs(n);
	if (n_abs <= cam_idle_zone)
		return (0.0);
	double s = (n_abs - cam_idle_zone) / (1.0 - cam_idle_zone);
	double shift_fraction = (n < 0 ? -s : s);
	return (shift_fraction * cam_overdrift_max * size * (scale - 1));
}
static void
update_cam_target(int pointer_x, int pointer_y)
{
	double target_x = r.cam.base.x + get_shift(pointer_x, r.win_size.w, r.cam.scale);
	double target_y = r.cam.base.y + get_shift(pointer_y, r.win_size.h, r.cam.scale);
	set_pos(&r.cam.target, target_x, target_y);
	clamp_cam_pos(&r.cam.target);
	r.cam.animating = true;
}
static void
zoom_cam_pos(Point *pos, int x, int y, double ratio)
{
	set_pos(pos, ratio * (pos->x + x) - x, ratio * (pos->y + y) - y);
	clamp_cam_pos(pos);
}
void
toggle_overdrift(const Arg *arg)
{
	UNUSED(arg);
	r.cam.overdrift ^= 1;
}

static void
scale_win(int x, int y, double factor)
{
	double old_scale = r.cam.scale;
	double max_scale = 1.0 + XFixedToDouble(INT_MAX) / MAX(r.win_size.w, r.win_size.h);
	r.cam.scale = MAX(1, MIN(max_scale, r.cam.scale * factor));
	double ratio = r.cam.scale / old_scale;
	zoom_cam_pos(&r.cam.base, x, y, ratio);
	zoom_cam_pos(&r.cam.origin, x, y, ratio);
	update_cam_target(x, y);
	transform_and_render();
}
void
zoom(const Arg *arg)
{
	const int dir = arg->i;
	scale_win(r.ev.xbutton.x, r.ev.xbutton.y, exp((double)dir * 0.2));
}

static bool
is_panning(void)
{
	return (r.cam.panning_pos.x != PANNING_POS_UNSET &&
	    r.cam.panning_pos.y != PANNING_POS_UNSET);
}
static void
set_panning_pos(double x, double y)
{
	r.cam.panning_pos = (Point){ .x = x, .y = y };
}
static void
start_panning(void)
{
	set_panning_pos(r.ev.xbutton.x, r.ev.xbutton.y);
}
static void
stop_panning(void)
{
	set_panning_pos(PANNING_POS_UNSET, PANNING_POS_UNSET);
}
static void
pan_cam(int pointer_x, int pointer_y)
{
	double diff_x = r.cam.panning_pos.x - pointer_x;
	double diff_y = r.cam.panning_pos.y - pointer_y;
	r.cam.base.x += diff_x * panning_amplifier;
	r.cam.base.y += diff_y * panning_amplifier;
	clamp_cam_pos(&r.cam.base);
	r.cam.target = r.cam.base;
	r.cam.animating = true;
	set_panning_pos(pointer_x, pointer_y);
	transform_and_render();
}

void
handle_motion(int x, int y)
{
	if (is_panning())
		pan_cam(x, y);
	else if (r.cam.overdrift)
		update_cam_target(x, y);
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
handle_button_press(unsigned int button, unsigned int mask)
{
	for (size_t i = 0; i < LEN(buttons); i++) {
		if (buttons[i].button != button || buttons[i].mask != mask)
			continue;
		buttons[i].func(&buttons[i].arg);
	}
	if (button == panning_button)
		start_panning();
}
static void
handle_button_release(unsigned int button)
{
	if (button == panning_button)
		stop_panning();
}
static void
handle_event(XEvent *ev)
{
	switch (ev->type) {
	case KeyPress:
		handle_key(XLookupKeysym(&ev->xkey, 0), ev->xkey.state);
		break;
	case ButtonPress:
		handle_button_press(ev->xbutton.button, ev->xbutton.state);
		break;
	case ButtonRelease:
		handle_button_release(ev->xbutton.button);
		break;
	case MotionNotify:
		handle_motion(ev->xmotion.x, ev->xmotion.y);
		break;
	}
}

static void
main_loop(void)
{
	while (!is_quit) {
		while (r.cam.animating && XPending(r.dpl) == 0) {
			animate_cam_step();
			usleep(FRAME_USEC);
		}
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
		.event_mask = KeyPressMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
	};
	r.win = XCreateWindow(r.dpl, r.root, 0, 0, r.win_size.w, r.win_size.h,
	    0, DefaultDepth(r.dpl, scr), InputOutput, r.vis, CWBackPixmap |
	    CWOverrideRedirect | CWEventMask, &set_win_attrs);

	init_cam();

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
