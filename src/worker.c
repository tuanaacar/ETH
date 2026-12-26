#include "common.h"
/* Deney 3 için iki tüketici ters sırada iki tamponu kilitler.
   İkinci kilitte trylock kullanarak süre bitince çıkabiliyoruz. */
static void deadlock_worker(Worker *w) {
    Buffer *a=&buffers[w->in],*b=&buffers[w->out];
    double t=now_ms();atomic_store(&w->blocked,1);
    pthread_mutex_lock(&a->mutex);atomic_store(&w->blocked,0);
    w->wait_ms+=now_ms()-t;w->waits++;
    atomic_store(&w->held,w->in);log_event(w,"kilit aldı",a,0);
    atomic_fetch_add(&ready,1);
    while(atomic_load(&ready)<2&&!atomic_load(&stopped))pause_ms(1);
    atomic_store(&w->wanted,w->out);atomic_store(&w->blocked,1);t=now_ms();
    log_event(w,"ikinci kilidi bekliyor",b,0);
    while(!atomic_load(&stopped)) {
        if(!pthread_mutex_trylock(&b->mutex)){log_event(w,"kilit aldı",b,0);pthread_mutex_unlock(&b->mutex);break;}
        pause_ms(10);
    }
    w->wait_ms+=now_ms()-t;w->waits++;
    atomic_store(&w->wanted,-1);atomic_store(&w->blocked,0);atomic_store(&w->held,-1);
    log_event(w,"kilit bıraktı",a,0);pthread_mutex_unlock(&a->mutex);
}
void *worker_run(void *arg) {
    Worker *w=arg;int value=1;
    if(w->special){deadlock_worker(w);return NULL;}
    while(!atomic_load(&stopped)) {
        if(w->in<0){pause_ms(w->delay);if(!put(&buffers[w->out],w,value++))break;}
        else {
            if(!take(&buffers[w->in],w,&value))break;
            pause_ms(w->delay);
            if(w->out>=0&&!put(&buffers[w->out],w,value+1))break;
        }
    }
    return NULL;
}
