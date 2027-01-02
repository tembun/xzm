#include "util.h"

double
clamp(double value, double min, double max)
{
	return (MAX(min, MIN(value, max)));
}
