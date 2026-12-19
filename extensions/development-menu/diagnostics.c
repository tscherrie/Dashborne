/* Read-only Extra page. No credentials, device IDs, network settings, or raw
   log messages are exposed. Only events in the current startup are counted. */
#include "dashborne_extension.h"
typedef __SIZE_TYPE__ usize;
extern void *calloc(usize,usize);
extern void free(void *);
extern int snprintf(char *,usize,const char *,...),sscanf(const char *,const char *,...);
extern int strcmp(const char *,const char *),strncmp(const char *,const char *,usize);
extern void *fopen(const char *,const char *);
extern int fclose(void *),fseek(void *,long,int);
extern long ftell(void *);
extern char *fgets(char *,int,void *);
extern usize fread(void *,usize,usize,void *);
extern int ferror(void *);
extern unsigned long crc32(unsigned long,const unsigned char *,unsigned int);

#define ACTIVITY "dashborneExtension_diagnostics"
#define PANEL "/mnt/extsd/Dashborne/extensions/development-menu/assets/diagnostics.ftu"
struct status {
    int boot,widgets;
    unsigned int count;
    const char *mirror;
};
static void record(struct status *v,const char *line) {
    if(!strcmp(line,"startup\n"))*v=(struct status){.boot=1,.mirror="Inactive"};
    if(!v->boot)return;
    if(!strncmp(line,"extensions: activated ",22))++v->count;
    if(!strcmp(line,"extensions: activated screen-mirroring\n"))v->mirror="Ready";
    if(!strcmp(line,"extension: widgets: native child views ready\n"))v->widgets=1;
    if(!strcmp(line,"extension: screen-mirroring: starting AirPlay\n"))v->mirror="AirPlay requested";
    if(!strcmp(line,"extension: screen-mirroring: starting Miracast\n"))v->mirror="Miracast requested";
    if(!strcmp(line,"extension: screen-mirroring: decoder ready and video plane shown\n"))v->mirror="Video displayed";
    if(!strcmp(line,"extension: screen-mirroring: receiver or restoration failed\n"))v->mirror="Receiver error";
    if(!strcmp(line,"extension: screen-mirroring: viewer paused; stock mode restored and restart queued\n"))
        v->mirror="Viewer closed";
}
static struct status events(void) {
    struct status s={0};char line[256];
    void *f=fopen("/mnt/extsd/Dashborne/loader.log","r");
    if(!f)return s;
    if(!fseek(f,0,2)) {
        long end=ftell(f);
        if(end>=0 && !fseek(f,end>32768?end-32768:0,0)) {
            if(end>32768)(void)fgets(line,sizeof(line),f);
            while(fgets(line,sizeof(line),f))record(&s,line);
            if(ferror(f))s=(struct status){0};
        }
    }
    fclose(f);return s;
}
static int matches(const char *path,unsigned size,unsigned long sum) {
    void *f=fopen(path,"rb");if(!f)return 0;
    unsigned count=0;unsigned long crc=0;unsigned char block[4096];usize n;
    while((n=fread(block,1,sizeof(block),f))) {
        if(n>size-count){fclose(f);return 0;}
        count+=(unsigned)n;crc=crc32(crc,block,(unsigned)n);
    }
    int ok=!ferror(f) && count==size && crc==sum;fclose(f);return ok;
}
static const struct dashborne_host *api;
static void *table[17],*live;
static int pending,closing;
static void (*ctor)(void *),(*dtor)(void *),(*base_created)(void *);
static void *(*find)(void *,int),*(*context)(void);
static void (*text)(void *,const char *);
static int (*id_of)(void *);
static void (*open_activity)(void *,const char *,void *),(*close_activity)(void *,const char *);
static const char *layout(void *s){(void)s;return "../../.." PANEL;}
static void label(void *s,int i,const char *value) {
    void *p=find(s,598120+i);if(p)text(p,value);
}
static void render(void *s) {
    char line[192],value[64];unsigned int v;
    label(s,0,"Unavailable");label(s,1,"Unavailable");
    void *f=fopen("/proc/uptime","r");
    if(f) {
        if(fgets(line,sizeof(line),f) && sscanf(line,"%u",&v)==1) {
            snprintf(value,sizeof(value),"%u h  %02u min  %02u s",v/3600,v/60%60,v%60);label(s,0,value);
        }
        fclose(f);
    }
    f=fopen("/proc/meminfo","r");
    if(f) {
        while(fgets(line,sizeof(line),f))if(sscanf(line,"MemAvailable: %u",&v)==1) {
            snprintf(value,sizeof(value),"%u MiB",v/1024);label(s,1,value);break;
        }
        fclose(f);
    }
    snprintf(value,sizeof(value),"%u entries",api->extra_count(api));label(s,2,value);
    struct status t=events();
    snprintf(value,sizeof(value),"%u",t.count);
    label(s,3,t.boot?value:"Log unavailable");
    label(s,4,t.boot?(t.widgets?"Registered":"Inactive"):"Log unavailable");
    label(s,5,t.boot?t.mirror:"Log unavailable");
}
static int back(void *s) {
    (void)s;if(!closing){closing=1;close_activity(context(),ACTIVITY);}return 1;
}
static void click(void *s,void *c) {
    if(closing)return;
    int id=id_of(c);if(id==298100)back(s);else if(id==298101)render(s);
}
static void created(void *s) {base_created(s);pending=closing=0;render(s);}
static void resumed(void *s) {closing=0;render(s);}
static void destroy_only(void *s){if(s==live)live=0;pending=0;dtor(s);}
static void destroy(void *s){destroy_only(s);free(s);}
static void secondary(void *s){destroy_only((char *)s-sizeof(void *));}
static void secondary_delete(void *s){destroy((char *)s-sizeof(void *));}
static void *create(void) {
    if(live)return 0;
    void **p=calloc(6,sizeof(void *));if(!p){pending=0;return 0;}
    ctor(p);p[0]=table+2;p[1]=table+14;live=p;return p;
}
static void show(void) {
    if(!api||live||pending)return;
    pending=1;open_activity(context(),ACTIVITY,0);
}
int diagnostics_start(const struct dashborne_host *h) {
    if(api||!h->register_activity||!h->register_extra||!h->extra_count||
       !matches("/lib/libeasyui.so",826052,0xece0feecul)||!matches(PANEL,742,0x14352e69ul))return -1;
#define BIND(v,s) do{*(void **)(&(v))=h->resolve(h->ui_runtime,s);if(!(v))return -1;}while(0)
    BIND(ctor,"_ZN8ActivityC1Ev");BIND(dtor,"_ZN8ActivityD1Ev");BIND(base_created,"_ZN7BaseApp8onCreateEv");
    BIND(find,"_ZN7BaseApp15findControlByIDEi");BIND(text,"_ZN10ZKTextView7setTextEPKc");
    BIND(id_of,"_ZNK6ZKBase5getIDEv");BIND(context,"_ZN13EasyUIContext11getInstanceEv");
    BIND(open_activity,"_ZN13EasyUIContext12openActivityEPKcP6Intent");
    BIND(close_activity,"_ZN13EasyUIContext13closeActivityEPKc");
#undef BIND
    void **v=h->resolve(h->ui_runtime,"_ZTV8Activity");
    if(!v||v[6]!=(void *)base_created||(__PTRDIFF_TYPE__)v[12]!=-(__PTRDIFF_TYPE__)sizeof(void *))return -1;
    for(int i=0;i<17;i++)table[i]=v[i];
    table[2]=(void *)destroy_only;table[3]=(void *)destroy;table[4]=(void *)click;table[5]=(void *)layout;
    table[6]=(void *)created;table[9]=(void *)resumed;table[11]=(void *)back;
    table[14]=(void *)secondary;table[15]=(void *)secondary_delete;
    api=h;
    if(h->register_activity(h,ACTIVITY,create)||h->register_extra(h,"diagnostics","DASH diagnostics",
       "Read-only memory, uptime, extensions, widget and mirroring status.",show))return -1;
    h->log(h,"development-menu: read-only diagnostics ready in Extra");return 0;
}
int diagnostics_stop(void) {
    if(live||pending)return -1;
    api=0;return 0;
}
