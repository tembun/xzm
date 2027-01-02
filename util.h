#ifndef UTIL_H_
#define UTIL_H_
#include <X11/Xlib.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define LEN(x) (sizeof(x) / sizeof(x)[0])
#define UNUSED(x) ((void)(x))

#define MOUSE_WHEEL_UP Button4
#define MOUSE_WHEEL_DOWN Button5

double clamp(double value, double min, double max);
#endif /* UTIL_H_ */
