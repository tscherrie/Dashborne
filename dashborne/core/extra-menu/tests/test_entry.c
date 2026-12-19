#include <assert.h>
#include <stdio.h>
#include <string.h>
#define open test_open
#define read test_read
#define close test_close
#define mprotect test_mprotect
#define fopen test_fopen
#define fgets test_fgets
#define fclose test_fclose
#include "../menu.c"
#undef open
#undef read
#undef close
#undef mprotect
#undef fopen
#undef fgets
#undef fclose
void *test_fopen(const char *p,const char *m){(void)p;(void)m;return 0;}
char *test_fgets(char *b,int n,void *f){return fgets(b,n,f);}
int test_fclose(void *f){return fclose(f);}
static unsigned char activity[128];
static int window,button,shown,registered,resets,removed,opens,clicks,touches,timer_calls,missing,protect_fail;
static void *expected_self;
static int readable;
static unsigned int remaining;
static int december,protect_calls;
int device_extra_layout(void){return december;}
int test_open(const char *path,int flags,...) {
    assert(!strcmp(path,"/lib/libeasyui.so") && !flags);
    remaining=826052;return readable?1:-1;
}
int test_read(int fd,void *p,unsigned int n) {
    assert(fd==1);
    if(n>remaining)n=remaining;
    memset(p,0,n);remaining-=n;return (int)n;
}
int test_close(int fd){assert(fd==1);return 0;}
unsigned long crc32(unsigned long c,const unsigned char *p,unsigned int n){(void)c;(void)p;(void)n;return 0xece0feecu;}
int test_mprotect(void *p,usize n,int flags){(void)p;(void)n;(void)flags;++protect_calls;return protect_fail?-1:0;}
int extra_window_bind(const struct dashborne_host *h){(void)h;return 0;}
int extra_window_cleanup(void){return 0;}
void extra_window_open(void){assert(!shown);++opens;}
static void *find(void *p,int id){assert(p==activity);if(id==299200)return missing?0:&button;assert(id==EXTRA_WINDOW);return missing?0:&window;}
static int shown_now(void *p){assert(p==&window);return shown;}
static void show(void *p,int v){assert(p==&window);shown=v;}
static int identify(void *p){assert(p==&button);return 299200;}
static int stock_touch(void *p,const void *event){assert(p==expected_self);(void)event;++touches;return 1;}
static int stock_tick(void *p,int id){assert(p==expected_self && id!=EXTRA_TIMER);++timer_calls;return 7;}
static void stock_click(void *p,void *c){assert(p==activity);(void)c;++clicks;}
static void reg(void *p,int id,int ms){assert(p==activity && id==EXTRA_TIMER && ms==4000);++registered;}
static void reset(void *p,int id,int ms){assert(p==activity && id==EXTRA_TIMER && ms==4000);++resets;}
static void unreg(void *p,int id){assert(p==activity && id==EXTRA_TIMER);++removed;}
static int created_calls,parsed,bound;
static void stock_created(void *p){assert(p==activity);++created_calls;}
static void construct_json(void *p,int type){assert(p && !type);}
static void construct_reader(void *p){assert(p);}
static void destruct(void *p){assert(p);}
static int parse(void *r,const char *first,const char *last,void *j,int comments){
    assert(r && j && !comments && last-first==(long)sizeof(entry_document)-1);
    assert(strstr(first,"window__zz_extra"));++parsed;return 1;
}
static void children(void *root,const void *j){assert(root==&window && j);missing=0;}
static void bind_click(void *control,void *target){assert(control==&button && target==activity);++bound;}
static const char *reason,*missing_binding;
static _Alignas(4096) void *dashboard[64];
static const char secondary_timer_symbol[]="_ZThn4_N16dash1actActivity7onTimerEi";
static const char secondary_touch_symbol[]="_ZThn40_N16dash1actActivity12onTouchEventERK11MotionEvent";
static void record(const struct dashborne_host *api,const char *message) {
    assert(api==host && !reason);reason=message;
}
static void *resolve(void *handle,const char *symbol) {
    (void)handle;
    if(missing_binding && !strcmp(symbol,missing_binding))return 0;
    if(!strcmp(symbol,"_ZTV16dash1actActivity"))return dashboard;
    if(!strcmp(symbol,secondary_timer_symbol))return (void *)stock_tick;
    if(!strcmp(symbol,secondary_touch_symbol))return (void *)stock_touch;
    return (void *)stock_click;
}
static unsigned int total(const struct dashborne_host *h){(void)h;return 0;}
static int entry(const struct dashborne_host *h,unsigned int n,struct dashborne_extra_entry *out) {
    (void)h;(void)n;(void)out;return -1;
}
static int launch(const struct dashborne_host *h,unsigned int n){(void)h;(void)n;return -1;}
static int register_window(const struct dashborne_host *h,const char *name,void *(*factory)(void)) {
    (void)h;(void)name;(void)factory;return -1;
}
static void reject_at(const char *missing_symbol,const char *expected) {
    struct dashborne_host api={.abi_version=DASHBORNE_EXTENSION_ABI,.struct_size=sizeof(api),
        .log=record,.resolve=resolve,.extra_count=total,.extra_entry=entry,.open_extra=launch,
        .register_activity=register_window};
    void *before[64];memcpy(before,dashboard,sizeof(before));
    reason=0;missing_binding=missing_symbol;protect_calls=0;
    assert(core_extra_start(&api)==-1 && reason && !strcmp(reason,expected));
    assert(!installed && !core_extra_stop() && !host && !table && !page);
    assert(!protect_calls && !memcmp(before,dashboard,sizeof(before)));
}
static void check_dashboard_layout(int new_layout,int timer_slot,int touch_slot) {
    december=new_layout;
    memset(dashboard,0,sizeof(dashboard));
    dashboard[4]=dashboard[7]=dashboard[17]=dashboard[6]=(void *)stock_click;
    dashboard[timer_slot]=(void *)stock_tick;
    dashboard[touch_slot]=(void *)stock_touch;
    reject_at(secondary_timer_symbol,"extra-menu: missing callback secondary timer");
    dashboard[timer_slot]=(void *)stock_touch;
    reject_at(0,"extra-menu: callback mismatch secondary timer");
    dashboard[timer_slot]=(void *)stock_tick;
    reject_at(secondary_touch_symbol,"extra-menu: missing callback secondary touch");
    dashboard[touch_slot]=(void *)stock_tick;
    reject_at(0,"extra-menu: callback mismatch secondary touch");
    dashboard[touch_slot]=(void *)stock_touch;
    /* All six checks passed. The host mock deliberately makes mapping unavailable. */
    reject_at(0,"extra-menu: cannot read page mappings");
}
int main(void) {
    find_control=find;is_visible=shown_now;visible=show;id_of=identify;
    original_click=stock_click;original_touch=original_touch_secondary=stock_touch;
    original_timer=original_timer_secondary=stock_tick;
    register_timer=reg;reset_timer=reset;unregister_timer=unreg;
    original_create=stock_created;reader_ctor=construct_reader;reader_dtor=json_dtor=destruct;
    json_ctor=construct_json;json_parse=parse;parse_controls=children;listener=bind_click;
    ((void **)activity)[2]=&window;missing=1;created(activity);
    assert(created_calls==1 && parsed==1 && bound==1);
    created(activity);assert(created_calls==2 && parsed==1 && bound==1);
    expected_self=activity;
    assert(touched(activity,&button)==1 && shown && registered==1 && resets==1);
    assert(touched(activity,&button)==1 && registered==1 && resets==2 && touches==2);
    assert(timer(activity,6)==7 && shown && timer_calls==1);
    assert(timer(activity,EXTRA_TIMER)==0 && !shown);
    expected_self=activity+10*sizeof(void *);
    assert(touched_secondary(expected_self,&button)==1 && shown && registered==2);
    expected_self=activity+sizeof(void *);
    assert(timer_secondary(expected_self,6)==7 && timer_calls==2);
    assert(timer_secondary(expected_self,EXTRA_TIMER)==0 && !shown);
    expected_self=activity;touched(activity,&button);clicked(activity,&button);
    assert(opens==1 && removed==1 && !shown);clicked(activity,0);assert(clicks==1);
    missing=1;int previous=resets;touched(activity,&button);assert(resets==previous && !shown);
    assert(timer(activity,EXTRA_TIMER)==0);missing=0;
    touched(activity,0);assert(!shown);
    void *native[64]={0};table=native;installed=1;host=(void *)1;
    void *callbacks[]={(void *)clicked,(void *)timer,(void *)touched,(void *)timer_secondary,(void *)touched_secondary,(void *)created};
    for(int i=0;i<6;++i){saved[i]=(void *)stock_touch;native[indices[i]]=callbacks[i];}
    native[52]=(void *)stock_tick;assert(core_extra_stop()==-1 && installed && native[4]==(void *)clicked);
    native[52]=(void *)touched_secondary;protect_fail=1;assert(core_extra_stop()==-1 && installed);
    protect_fail=0;assert(!core_extra_stop() && !installed && !host);
    for(int i=0;i<6;++i)assert(native[indices[i]]==(void *)stock_touch);
    reject_at(0,"extra-menu: UI runtime fingerprint check failed");
    readable=1;
    reject_at("_ZN4Json5ValueC1ENS_9ValueTypeE","extra-menu: missing UI binding json_ctor");
    reject_at("_ZN16dash1actActivity7onClickEP6ZKBase","extra-menu: missing callback click");
    reject_at(0,"extra-menu: callback mismatch click");
    check_dashboard_layout(0,24,52);
    check_dashboard_layout(1,25,53);
    december=0;
    reject_at(0,"extra-menu: callback mismatch secondary timer");
    check_dashboard_layout(0,24,52);
    puts("Extra entry: touch delegation, timeout/rearming, secondary callbacks, missing controls and cleanup passed");
}
