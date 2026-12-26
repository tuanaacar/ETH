#include "common.h"
#include <ctype.h>
static int find_buffer(char c) {
    for(int i=0;i<nb;i++) if(buffers[i].name==c) return i;
    return -1;
}
static int find_worker(const char *s) {
    for(int i=0;i<nw;i++) if(!strcmp(workers[i].name,s)) return i;
    return -1;
}
/* Satır sonundaki açıklamaları silip bağlantıları ve süreleri okuyoruz. */
int parse_config(const char *path) {
    FILE *f=fopen(path,"r");
    if(!f){perror(path); return -1;}
    char line[256], s[256]; int lineno=0;
    while(fgets(line,sizeof line,f)) {
        lineno++; char *comment=strstr(line,"//"); if(comment)*comment=0;
        int j=0; for(int i=0;line[i];i++) if(!isspace((unsigned char)line[i])) s[j++]=line[i]; s[j]=0;
        if(!j) continue;
        char c, name[16], a[16], b[16], d[16], extra; int val;
        if(sscanf(s,"%c[%d]%c",&c,&val,&extra)==2 && strchr(s,'[')) {
            if(c<'A'||c>'Z'||val<1||val>100000||nb==MAX_B||find_buffer(c)>=0) goto bad;
            init_buffer(&buffers[nb++],c,val);
        } else if(sscanf(s,"t:%d%c",&val,&extra)==1) {
            if(val<1||val>3600) goto bad;
            duration=val;
        } else if(strchr(s,'>')) {
            int n=sscanf(s,"%15[^>]>%15[^>]>%15[^>]",a,b,d);
            if(n<2||nw==MAX_T) goto bad;
            Worker *w=&workers[nw]; w->in=w->out=-1;
            if(n==2 && a[0]=='P' && strlen(b)==1) {strcpy(w->name,a);w->out=find_buffer(b[0]);if(w->out<0)goto bad;}
            else if(a[0]>='A'&&a[0]<='Z'&&strlen(a)==1&&b[0]=='C') {
                strcpy(w->name,b);w->in=find_buffer(a[0]);if(w->in<0)goto bad;
                if(n==3){if(strlen(d)!=1)goto bad;w->out=find_buffer(d[0]);if(w->out<0)goto bad;}
            } else goto bad;
            if(find_worker(w->name)>=0)goto bad;
            atomic_init(&w->held,-1);atomic_init(&w->wanted,-1);atomic_init(&w->blocked,0); nw++;
        } else if(sscanf(s,"%15[^:]:%d%c",name,&val,&extra)==2) {
            int i=find_worker(name); if(i<0||val<1||val>60000)goto bad; workers[i].delay=val;
        } else if(!strncmp(s,"deadlock=",9)) {
            if(sscanf(s+9,"%15[^,],%15s",a,b)!=2)goto bad;
            int i=find_worker(a),k=find_worker(b);
            if(i<0||k<0||i==k)goto bad;
            Worker *x=&workers[i],*y=&workers[k];
            if(x->in<0||x->out<0||x->in!=y->out||x->out!=y->in||x->in==x->out)goto bad;
            x->special=y->special=1;
        } else goto bad;
    }
    fclose(f);
    if(nb<1||nw<3||duration<1) {fprintf(stderr,"Eksik yapılandırma\n");return -1;}
    for(int i=0;i<nw;i++) if(!workers[i].delay){fprintf(stderr,"%s süresi eksik\n",workers[i].name);return -1;}
    return 0;
bad:
    fprintf(stderr,"Yapılandırma hatası, satır %d: %s\n",lineno,s);fclose(f);return -1;
}
