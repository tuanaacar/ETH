#include "common.h"
Buffer buffers[MAX_B];Worker workers[MAX_T];
int nb,nw,duration;atomic_int stopped,ready;double start_ms;
double now_ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.0+t.tv_nsec/1000000.0;}
void pause_ms(int ms){struct timespec t={ms/1000,(ms%1000)*1000000L};while(nanosleep(&t,&t)&&errno==EINTR);}
/* İki iş parçacığının karşılıklı beklemesini kontrol ediyoruz. */
static int cycle(void) {
    for(int i=0;i<nw;i++)for(int j=i+1;j<nw;j++){
        int hi=atomic_load(&workers[i].held),hj=atomic_load(&workers[j].held);
        if(hi>=0&&hj>=0&&atomic_load(&workers[i].wanted)==hj&&atomic_load(&workers[j].wanted)==hi){
            printf("%9.3f ms | DEADLOCK | %s <-> %s\n",now_ms()-start_ms,workers[i].name,workers[j].name);return 1;
        }
    }
    return 0;
}
int main(int argc,char **argv) {
    if(argc!=2){fprintf(stderr,"Kullanım: %s config.txt\n",argv[0]);return 1;}
    if(parse_config(argv[1]))return 1;
    start_ms=now_ms();int deadlocks=0,active=0,created=0;
    for(int i=0;i<nw;i++){
        if(pthread_create(&workers[i].tid,NULL,worker_run,&workers[i])){fprintf(stderr,"Thread oluşturulamadı\n");atomic_store(&stopped,1);break;}
        created++;
    }
    while(!atomic_load(&stopped)&&now_ms()-start_ms<duration*1000.0){
        pause_ms(100);
        if(!active&&cycle()){deadlocks++;active=1;}
        /* Her saniye bekleyen iş parçacığı sayısını ekrana yaz. */
        static int tick=0;if(++tick%10==0){int count=0;for(int i=0;i<nw;i++)count+=atomic_load(&workers[i].blocked);printf("%9.3f ms | MONITOR | bloke=%d\n",now_ms()-start_ms,count);}
    }
    atomic_store(&stopped,1);
    for(int i=0;i<nb;i++){pthread_cond_broadcast(&buffers[i].not_empty);pthread_cond_broadcast(&buffers[i].not_full);}
    for(int i=0;i<created;i++)pthread_join(workers[i].tid,NULL);
    double elapsed=(now_ms()-start_ms)/1000.0, wait=0;unsigned long p=0,c=0,n=0;
    for(int i=0;i<nw;i++){Worker *w=&workers[i];p+=w->produced;c+=w->consumed;n+=w->waits;wait+=w->wait_ms;
        printf("THREAD %s produced=%lu consumed=%lu wait_ms=%.3f waits=%lu\n",w->name,w->produced,w->consumed,w->wait_ms,w->waits);}
    printf("SUMMARY elapsed=%.3f produced=%lu consumed=%lu throughput=%.3f avg_wait_ms=%.3f blocked_ms=%.3f deadlocks=%d\n",elapsed,p,c,c/elapsed,n?wait/n:0,wait,deadlocks);
    for(int i=0;i<nb;i++){printf("BUFFER %c count=%d capacity=%d\n",buffers[i].name,buffers[i].count,buffers[i].capacity);pthread_mutex_destroy(&buffers[i].mutex);pthread_cond_destroy(&buffers[i].not_empty);pthread_cond_destroy(&buffers[i].not_full);free(buffers[i].data);}
    return created==nw?0:1;
}
