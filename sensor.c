#include "neuro.h"
#include <math.h>
#define PI 3.14159265358979323846
Sample simulate(unsigned i) {
    double t=(double)i/FS;
    double intended=0.8*sin(2*PI*0.35*t)+0.25*sin(2*PI*0.7*t);
    double freq=t<10?5.0:6.0;
    double phase=2*PI*(t<10?5*t:50+freq*(t-10));
    double tremor=(0.35+0.08*sin(2*PI*0.15*t))*sin(phase);
    double noise=0.025*sin(2*PI*31.7*t);
    return (Sample){.index=i,.raw=intended+tremor+noise,.intended=intended,.tremor=tremor};
}
