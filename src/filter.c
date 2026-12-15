#include "neuro.h"
#include <math.h>
#define PI 3.14159265358979323846
/* Sliding spectral scan, followed by a frequency-adaptive LMS canceller. */
double process(Filter *f,double raw) {
    f->low += 0.08*(raw-f->low);
    double high=raw-f->low;
    f->history[f->pos]=high;
    f->pos=(f->pos+1)%WINDOW;
    f->count++;
    if(f->count>=WINDOW && (f->count-WINDOW)%50==0) {
        double best=0, freq=4;
        for(double hz=3;hz<=8.01;hz+=0.25) {
            double re=0,im=0;
            for(unsigned j=0;j<WINDOW;j++) {
                double x=f->history[(f->pos+j)%WINDOW]*(0.5-0.5*cos(2*PI*j/(WINDOW-1)));
                double a=2*PI*hz*j/FS;
                re+=x*cos(a); im+=x*sin(a);
            }
            double power=re*re+im*im;
            if(power>best){best=power;freq=hz;}
        }
        if(fabs(freq-f->frequency)>0.3){f->weight_s=0;f->weight_c=0;}
        f->frequency=freq;
        f->amplitude=4*sqrt(best)/(WINDOW-1);
    }
    if(f->count<WINDOW || f->amplitude<0.06) return raw;
    f->phase=fmod(f->phase+2*PI*f->frequency/FS,2*PI);
    double s=sin(f->phase),c=cos(f->phase);
    double estimate=f->weight_s*s+f->weight_c*c;
    double error=raw-estimate;
    f->weight_s+=0.035*error*s;
    f->weight_c+=0.035*error*c;
    return error;
}
