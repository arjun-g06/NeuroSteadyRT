#define _POSIX_C_SOURCE 200809L
#include "neuro.h"
#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <errno.h>
#include <string.h>
static Sample queue[CAPACITY];
static unsigned head,tail,used,dropped,total=2000;
static int done,failed;
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ready=PTHREAD_COND_INITIALIZER;
static int64_t now_ns(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (int64_t)t.tv_sec*1000000000LL+t.tv_nsec;}
static void finish(void){pthread_mutex_lock(&lock);done=1;pthread_cond_signal(&ready);pthread_mutex_unlock(&lock);}
static void *producer(void *arg){
    (void)arg;
    int64_t start=now_ns()+PERIOD_NS;
    for(unsigned i=0;i<total;i++){
        int64_t target=start+(int64_t)i*PERIOD_NS;
        struct timespec ts={.tv_sec=target/1000000000LL,.tv_nsec=target%1000000000LL};
        int rc; do{rc=clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&ts,NULL);}while(rc==EINTR);
        if(rc){fprintf(stderr,"clock_nanosleep: %s\n",strerror(rc));failed=1;break;}
        Sample s=simulate(i);s.release_ns=target;s.sampled_ns=now_ns();
        pthread_mutex_lock(&lock);
        if(used==CAPACITY)dropped++;
        else{queue[head]=s;head=(head+1)%CAPACITY;used++;pthread_cond_signal(&ready);}
        pthread_mutex_unlock(&lock);
    }
    finish();return NULL;
}
static void *consumer(void *arg){
    FILE *csv=arg;Filter f={0};unsigned n=0,miss=0,eval=0,previous=0;double before=0,after=0,lat_sum=0,lat_max=0,jit_max=0;
    for(;;){
        pthread_mutex_lock(&lock);
        while(!used&&!done)pthread_cond_wait(&ready,&lock);
        if(!used&&done){pthread_mutex_unlock(&lock);break;}
        Sample s=queue[tail];tail=(tail+1)%CAPACITY;used--;pthread_mutex_unlock(&lock);
        if(n&&s.index!=previous+1)f=(Filter){0};
        previous=s.index;
        double corrected=process(&f,s.raw);
        int64_t end=now_ns();double latency=(end-s.release_ns)/1000.0,jitter=(s.sampled_ns-s.release_ns)/1000.0;
        n++;lat_sum+=latency;if(latency>lat_max)lat_max=latency;if(fabs(jitter)>jit_max)jit_max=fabs(jitter);if(end>s.release_ns+PERIOD_NS)miss++;
        if(s.index>=3*FS){before+=pow(s.raw-s.intended,2);after+=pow(corrected-s.intended,2);eval++;}
        fprintf(csv,"%u,%.3f,%.7f,%.7f,%.7f,%.7f,%.2f,%.5f,%.3f,%.3f\n",s.index,(double)s.index/FS,s.raw,s.intended,s.tremor,corrected,f.frequency,f.amplitude,latency,jitter);
        if(s.index%FS==0)printf("t=%5.1fs | tremor=%4.2f Hz | raw=%+.3f | corrected=%+.3f | latency=%.1f us\n",(double)s.index/FS,f.frequency,s.raw,corrected,latency);
    }
    printf("\nSamples: %u | Dropped: %u | Deadline misses: %u\n",n,dropped,miss);
    printf("Mean latency: %.2f us | Max latency: %.2f us | Max release jitter: %.2f us\n",n?lat_sum/n:0,lat_max,jit_max);
    if(eval&&before>0)printf("RMS error before: %.5f | after: %.5f | reduction: %.2f%%\n",sqrt(before/eval),sqrt(after/eval),100*(1-sqrt(after/before)));
    return NULL;
}
int main(int argc,char **argv){
    if(argc>1){char *end;long seconds=strtol(argv[1],&end,10);if(*end||seconds<1||seconds>600){fprintf(stderr,"Usage: %s [seconds: 1-600]\n",argv[0]);return 1;}total=(unsigned)seconds*FS;}
    FILE *csv=fopen("neurosteady.csv","w");if(!csv){perror("fopen");return 1;}
    fprintf(csv,"sample,time_s,raw,intended,tremor,corrected,frequency_hz,band_amplitude,latency_us,release_jitter_us\n");
    pthread_t p,c;int rc=pthread_create(&c,NULL,consumer,csv);if(rc){fprintf(stderr,"consumer: %s\n",strerror(rc));fclose(csv);return 1;}
    rc=pthread_create(&p,NULL,producer,NULL);if(rc){fprintf(stderr,"producer: %s\n",strerror(rc));finish();pthread_join(c,NULL);fclose(csv);return 1;}
    pthread_join(p,NULL);pthread_join(c,NULL);int io_error=ferror(csv);if(fclose(csv))io_error=1;return failed||io_error?1:0;
}
