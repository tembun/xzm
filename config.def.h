#ifndef CONFIG_H_
#define CONFIG_H_
#include "util.h"
#include "xzm.h"

static const double cam_speed = 0.07;
static const bool is_overdrift_init = true;
static const double cam_idle_zone = 0.15; /* Fraction of the half-window */
static const double cam_overdrift_max = 0.01;

static const unsigned int panning_button = Button1;
static const double panning_amplifier = 2.0;

static const Key keys[] = {
	/* modifier		key	func			arg */
	{ 0,			XK_q,	quit,			{0} },
	{ 0,			XK_d,	toggle_overdrift,	{0} },
};
static const Button buttons[] = {
	/* mask		button			func	arg */
	{ 0,			MOUSE_WHEEL_UP,	zoom,	{ .i = 1 } },
	{ 0,			MOUSE_WHEEL_DOWN,	zoom,	{ .i = -1 } },
	{ 0,			Button3,		quit,	{0} },
};
#endif /* CONFIG_H_ */
