#ifndef NEURO_H
#define NEURO_H
#include <stdint.h>
#define FS 100
#define WINDOW 200
#define CAPACITY 256
#define PERIOD_NS 10000000L
typedef struct { unsigned index; double raw, intended, tremor; int64_t release_ns, sampled_ns; } Sample;
typedef struct { double history[WINDOW]; unsigned count, pos; double low, frequency, amplitude, phase, weight_s, weight_c; } Filter;
Sample simulate(unsigned index);
double process(Filter *f, double raw);
#endif
