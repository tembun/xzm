#ifndef CONFIG_H_
#define CONFIG_H_
#include "util.h"
#include "xzm.h"

static const Key keys[] = {
	/* modifier		key	func	arg */
	{ 0,			XK_q,	quit,	{0} },
};
static const Button buttons[] = {
	/* mask		button			func	arg */
	{ 0,			MOUSE_WHEEL_UP,	zoom,	{ .i = 1 } },
	{ 0,			MOUSE_WHEEL_DOWN,	zoom,	{ .i = -1 } },
};
#endif /* CONFIG_H_ */
