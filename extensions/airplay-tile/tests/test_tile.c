#include <assert.h>
#include <stdio.h>
#include <string.h>
#define dlopen fake_open
#define dlsym fake_sym
#define dlclose fake_close
#include "../extension.c"
static int state,opens,stops,hides,shows,shift,absent,refuse,failed;
static const void *owner;
static int start(const void *v,const int *r) {
    assert(v && !owner && r[2]==162 && r[3]==350);owner=v;opens++;return 0;
}
static int tick(const void *v) {assert(v==owner);return state;}
static int end(const void *v) {assert(v==owner);if(failed)return -1;owner=0;stops++;return 0;}
static const struct dashborne_airplay *get(void) {
    static const struct dashborne_airplay api={1,sizeof(api),start,tick,end};return &api;
}
void *fake_open(const char *path,int flags) {assert(path && flags==6);return absent?0:&state;}
void *fake_sym(void *lib,const char *symbol){assert(lib && !strcmp(symbol,"dashborne_airplay_v1"));return (void *)get;}
int fake_close(void *lib){assert(lib);return 0;}
static void log_line(const struct dashborne_host *h,const char *s){assert(h && s);}
static int owned(const struct dashborne_host *h,const void *p){return h && p==(void *)get;}
static void text(void *c,const char *msg){(void)c;assert(msg);}
static int area(struct dashborne_widget_view *v,int *r) {
    r[0]=182+shift;r[1]=64;r[2]=v->width-24;r[3]=350;return 1;
}
static int place(struct dashborne_widget_view *v,const int *r) {
    assert(v==active);
    if(r){if(refuse)return 0;assert(r[0]==214 && r[1]==64);shows++;}else hides++;
    return 1;
}
int main(void) {
    for(int w=250;w<=1550;w+=260)for(int x=0;x<=1920-w;++x) {
        int a[4]={x,65,w-24,350},r[4];
        assert(fit_tile(w,a,r) && !((r[0]|r[1]|r[2]|r[3])&1));
        assert(r[0]>=x && r[1]>=65 && r[0]+r[2]<=x+w-24 && r[1]+r[3]<=415);
    }
    int r[4];assert(!fit_tile(250,(int[]){-10,0,200,200},r));
    assert(!fit_tile(250,(int[]){1900,0,200,200},r));
    struct dashborne_host h={.log=log_line,.owns_callback=owned};host=&h;
    struct dashborne_widgets api={.text=text};widgets=&api;
    struct dashborne_widget_view v={.width=250,.height=458,.visible=1,.get_video_rect=area,.set_video_rect=place};
    assert(create(&v)==-1);v.struct_size=sizeof(v);assert(!create(&v));
    struct dashborne_widget_view other=v;
    absent=1;click(&v);assert(!active);absent=0;
    click(&v);assert(active==&v && opens==1);
    click(&other);assert(active==&v && opens==1);
    state=DB_AIRPLAY_WAIT;update(&v,1);assert(!shows);
    state=DB_AIRPLAY_VIDEO;update(&v,100001);update(&v,200001);assert(shows==2);
    state=DB_AIRPLAY_WAIT;update(&v,300001);assert(hides==1);
    state=DB_AIRPLAY_VIDEO;update(&v,400001);assert(shows==3);
    shift=1;update(&v,400002);assert(!active && stops==1 && hides==2);shift=0;
    click(&v);v.editing=1;update(&v,400003);assert(!active);v.editing=0;
    click(&v);v.visible=0;update(&v,400004);assert(!active);v.visible=1;
    click(&v);refuse=1;update(&v,400005);assert(!active);refuse=0;
    click(&v);failed=1;stop(&v);assert(restoring && active==&v);failed=0;click(&v);assert(!active);
    click(&v);destroy(&v);assert(!active && stops==opens);
    puts("AirPlay tile fit, lifecycle, exclusivity, visibility and cleanup passed");
}
