#ifndef MATH_UTILS_H
#define MATH_UTILS_H

#define VEC3_EPSILON 0.000001f

// convert degrees to radians
float to_radians(float degs);
// convert radians to degrees
float to_degrees(float rads);
float random_float();
float random_float(int a, int b);
int random_int(int a, int b);
float max(float a, float b);
float min(float a, float b);

#endif