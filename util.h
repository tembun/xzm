#ifndef UTIL_H_
#define UTIL_H_
#include <X11/Xlib.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define LEN(x) (sizeof(x) / sizeof(x)[0])
#define UNUSED(x) ((void)(x))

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

double clamp(double value, double min, double max);
void set_pos(Point *pos, double x, double y);
#endif /* UTIL_H_ */
