#include "common.h"
void init_buffer(Buffer *b,char name,int cap) {
    b->name=name;b->capacity=cap;b->data=calloc((size_t)cap,sizeof(int));
    if(!b->data){perror("calloc");exit(1);}
    pthread_mutex_init(&b->mutex,NULL);
    pthread_cond_init(&b->not_empty,NULL);pthread_cond_init(&b->not_full,NULL);
}
void log_event(Worker *w,const char *event,Buffer *b,int value) {
    printf("%9.3f ms | %s | %s | %c | %d\n",now_ms()-start_ms,w->name,event,b->name,value);
}
/* Kilit ve koşul değişkeni beklemelerini birlikte ölçüyoruz. */
static void lock_buffer(Buffer *b,Worker *w) {
    double t=now_ms();atomic_store(&w->blocked,1);
    pthread_mutex_lock(&b->mutex);atomic_store(&w->blocked,0);
    w->wait_ms+=now_ms()-t;w->waits++;
    log_event(w,"kilit aldı",b,0);
}
static void unlock_buffer(Buffer *b,Worker *w) {
    log_event(w,"kilit bıraktı",b,0);pthread_mutex_unlock(&b->mutex);
}
static void wait_buffer(Buffer *b,Worker *w,pthread_cond_t *cond) {
    double t=now_ms();atomic_store(&w->blocked,1);log_event(w,"bekliyor",b,0);
    /* Süreli bekleme kapanışta kaçırılmış bildirimlere karşı korur. */
    struct timespec ts;clock_gettime(CLOCK_REALTIME,&ts);ts.tv_nsec+=100000000;
    if(ts.tv_nsec>=1000000000){ts.tv_sec++;ts.tv_nsec-=1000000000;}
    pthread_cond_timedwait(cond,&b->mutex,&ts);
    atomic_store(&w->blocked,0);w->wait_ms+=now_ms()-t;w->waits++;
}
int put(Buffer *b,Worker *w,int value) {
    lock_buffer(b,w);
    while(b->count==b->capacity&&!atomic_load(&stopped))wait_buffer(b,w,&b->not_full);
    if(atomic_load(&stopped)){unlock_buffer(b,w);return 0;}
    b->data[b->tail]=value;b->tail=(b->tail+1)%b->capacity;b->count++;
    w->produced++;log_event(w,"üretti",b,value);pthread_cond_signal(&b->not_empty);
    unlock_buffer(b,w);return 1;
}
int take(Buffer *b,Worker *w,int *value) {
    lock_buffer(b,w);
    while(!b->count&&!atomic_load(&stopped))wait_buffer(b,w,&b->not_empty);
    if(atomic_load(&stopped)){unlock_buffer(b,w);return 0;}
    *value=b->data[b->head];b->head=(b->head+1)%b->capacity;b->count--;
    w->consumed++;log_event(w,"tüketti",b,*value);pthread_cond_signal(&b->not_full);
    unlock_buffer(b,w);return 1;
}
