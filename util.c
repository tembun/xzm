#include "util.h"

double
clamp(double value, double min, double max)
{
	return (MAX(min, MIN(value, max)));
}

void
set_pos(Point *pos, double x, double y)
{
	*pos = (Point){ .x = x, .y = y };
}
