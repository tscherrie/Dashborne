#include <assert.h>
#include <stdio.h>
#include <string.h>
#define dlopen fake_open
#define dlsym fake_sym
#define dlclose fake_close
#define open layer_open
#define read layer_read
#define close layer_close
#include "../extension.c"
static int state,opens,stops,hides,shows,shift,absent,refuse,failed,resize_failed,resizes;
static int layout_ok=1,layer_available=1,source_width=176,source_height=384,reads;
static int plane[4];
static char button[80],status[100];
static const char *pictures[5];
static unsigned int fills[5],base_color;
static struct db_media_rect image;
static void background_mock(void *b,unsigned int pixel){assert(b==button);base_color=pixel;}
static void fill_mock(void *b,int state,unsigned int pixel){assert(b==button);fills[state]=pixel;}
static void color_mock(void *b,int state,unsigned int pixel){
    assert(b==button && state>=0 && state<5 && pixel==0xffffffffu);
}
static void picture_mock(void *b,int state,const char *path){assert(b==button);pictures[state]=path;}
static void icon_mock(void *b,const struct db_media_rect *rect){assert(b==button);image=*rect;}
static void check_action(struct dashborne_widget_view *v) {
    /* A host without these optional APIs keeps the solid, opaque button. */
    assert(!db_media.picture);
    db_media=(struct db_media_ui){background_mock,fill_mock,color_mock,picture_mock,icon_mock};
    label(v,"Start",hint(v));
    assert(!base_color && !image.x && image.y==26 && image.w==360 && image.h==100);
    for(int i=0;i<5;++i)assert(!fills[i] && !strcmp(pictures[i],
        i==1 || i==3?DB_MEDIA_GRAPHITE:DB_MEDIA_BLUE));
    label(v,"Cancel","Waiting for iPhone");
    assert(!strcmp(pictures[0],DB_MEDIA_GRAPHITE) && !strcmp(pictures[1],DB_MEDIA_BLUE));
    db_media_button(v,DB_MEDIA_COMPACT);
    assert(!image.y && image.w==174 && image.h==50);
    destroy(v);
    assert(base_color && !image.w && !image.h);
    for(int i=0;i<5;++i)assert(fills[i] && !*pictures[i]);
}
static const void *owner;
int layer_open(const char *path,int flags,...) {
    assert(!strcmp(path,"/sys/class/disp/disp/attr/sys") && flags==0);
    return layer_available?42:-1;
}
int layer_read(int fd,void *data,unsigned int n) {
    assert(fd==42 && n>=512);++reads;
    return snprintf(data,n,"screen 0:\nBUF enable ch[1] fmt[ 0] crop[0,0,480,1920] frame[0,0,480,1920]\n"
        "BUF enable ch[0] lyr[0] fmt[ 77] fb[ %d, %d; 0,0; 0,0] crop[ 0, 0,%d,%d] frame[ %d,%d,%d,%d]\n",
        source_height,source_width,source_height,source_width,
        480-plane[1]-plane[3],plane[0],plane[3],plane[2]);
}
int layer_close(int fd){assert(fd==42);return 0;}
static int start(const void *v,const int *r) {
    assert(v && !owner);memcpy(plane,r,sizeof(plane));owner=v;opens++;return 0;
}
static int tick(const void *v) {assert(v==owner);return state;}
static int end(const void *v) {assert(v==owner);if(failed)return -1;owner=0;stops++;return 0;}
static int move_plane(const void *v,const int *r){
    assert(v==owner);if(resize_failed)return -1;
    memcpy(plane,r,sizeof(plane));resizes++;return 0;
}
static const struct dashborne_airplay *get(void) {
    static const struct dashborne_airplay api={1,sizeof(api),start,tick,end,move_plane};return &api;
}
void *fake_open(const char *path,int flags) {assert(path && flags==6);return absent?0:&state;}
static const struct dashborne_widgets *widget_api(void);
void *fake_sym(void *lib,const char *symbol){
    assert(lib);
    if(!strcmp(symbol,"dashborne_widgets_v1"))return (void *)widget_api;
    assert(!strcmp(symbol,"dashborne_airplay_v1"));return (void *)get;
}
int fake_close(void *lib){assert(lib);return 0;}
static void log_line(const struct dashborne_host *h,const char *s){assert(h && s);}
static int owned(const struct dashborne_host *h,const void *p){return h && p==(void *)get;}
static void text(void *c,const char *msg){assert(msg);if(c)snprintf(c,80,"%s",msg);}
static int add_widget(const struct dashborne_host *h,const struct dashborne_widget *w){
    assert(h==host && !strcmp(w->id,"airplay-tile"));
    assert(w->sizes==(1u<<DBW_4X2) && w->tab==DBW_SPECIAL && w->category==1);
    return 0;
}
static int remove_widget(const struct dashborne_host *h){assert(h==host);return 0;}
static const struct dashborne_widgets *widget_api(void){
    static const struct dashborne_widgets api={
        .abi_version=DASHBORNE_WIDGET_ABI,.struct_size=sizeof(api),
        .register_widget=add_widget,.unregister_widget=remove_widget,.text=text
    };
    return &api;
}
static int layout(struct dashborne_widget_view *v){assert(v);return layout_ok;}
static int area(struct dashborne_widget_view *v,int *r) {
    r[0]=630+shift;r[1]=11;r[2]=v->width;r[3]=v->height;return 1;
}
static int place(struct dashborne_widget_view *v,const int *r) {
    assert(v==active);
    if(r){if(refuse)return 0;assert(same_box(r,plane));shows++;}else hides++;
    return 1;
}
static void check_fit(void) {
    for(int w=250;w<=1550;w+=260)for(int x=0;x<=1920-w;++x)
    for(int fit=FIT_PORTRAIT;fit<=FIT_VIDEO;++fit)for(int y=10;y<=11;++y) {
        int a[4]={x,y,w,458},r[4];
        assert(fit_tile(fit,a,r) && !((r[0]|r[1]|r[2]|r[3])&1));
        assert(r[0]>=x && r[1]>=y && r[0]+r[2]<=x+w && r[1]+r[3]<=y+458);
        int dx=2*(r[0]-x)+r[2]-w,dy=2*(r[1]-y)+r[3]-458;
        assert(dx>=-2 && dx<=2 && dy>=-2 && dy<=2);
        assert(r[2]>=w-2 || r[3]>=456);
    }
    int r[4];assert(!fit_tile(FIT_PORTRAIT,(int[]){-10,0,200,200},r));
    assert(!fit_tile(FIT_LANDSCAPE,(int[]){1900,0,200,200},r));
    assert(!fit_tile(FIT_UNKNOWN,(int[]){0,0,250,458},r));
    assert(fit_tile(FIT_PORTRAIT,(int[]){370,11,770,458},r));
    assert(same_box(r,(int[]){650,12,210,456}));
    assert(fit_tile(FIT_LANDSCAPE,(int[]){370,11,770,458},r));
    assert(same_box(r,(int[]){370,62,770,356}));
    assert(fit_tile(FIT_VIDEO,(int[]){370,11,770,458},r));
    assert(same_box(r,(int[]){370,24,770,434}));
    const int centered[]={630,11,1030,458};
    assert(fit_tile(FIT_PORTRAIT,centered,r) && same_box(r,(int[]){1040,12,210,456}));
    assert(fit_tile(FIT_LANDSCAPE,centered,r) && same_box(r,(int[]){652,12,988,456}));
    assert(fit_tile(FIT_VIDEO,centered,r) && same_box(r,(int[]){740,12,810,456}));
}
static void check_source(void) {
    struct layer_observation obs={0};
    const int upright[]={650,12,210,456};
    assert(source_fit(1888,384)==FIT_UNKNOWN && source_fit(384,1888)==FIT_UNKNOWN);
    assert(source_fit(1290,2796)==FIT_PORTRAIT && source_fit(2796,1290)==FIT_LANDSCAPE);
    assert(source_fit(1920,1080)==FIT_VIDEO && source_fit(1,0)==FIT_UNKNOWN);
    assert(parse_layer("BUF enable fmt[77] crop[0,0,384,832] frame[12,650,456,210]",upright,&obs)==FIT_LANDSCAPE);
    assert(parse_layer("BUF enable fmt[77] crop[0,0,176,384] frame[650,12,210,456]",upright,&obs)==FIT_PORTRAIT);
    assert(parse_layer("BUF enable fmt[77] crop[0,0,384,832] frame[12,990,456,210]",upright,&obs)==FIT_UNKNOWN);
    assert(parse_layer("BUF enable fmt[77] crop[0,0,456,210] frame[12,650,456,210]",upright,&obs)==FIT_UNKNOWN);
    assert(parse_layer("BUF enable fmt[77] crop[0,0,384,1888] frame[12,650,456,210]",upright,&obs)==FIT_UNKNOWN);
    assert(parse_layer("BUF enable fmt[1] crop[0,0,384,832] frame[12,650,456,210]",upright,&obs)==FIT_UNKNOWN);
    assert(parse_layer("BUF disable fmt[77] crop[0,0,384,832] frame[12,650,456,210]",upright,&obs)==FIT_UNKNOWN);
    assert(parse_layer("BUF enable fmt[77] crop[0,0,384,832] frame[12,",upright,&obs)==FIT_UNKNOWN);
    char conflict[]="BUF enable fmt[77] crop[0,0,384,832] frame[12,650,456,210]\n"
                    "BUF enable fmt[77] crop[0,0,384,176] frame[12,650,456,210]";
    assert(!read_layers(conflict,upright,&obs));
}
int main(void) {
    check_fit();check_source();
    struct dashborne_host h={.abi_version=DASHBORNE_EXTENSION_ABI,.struct_size=sizeof(h),
        .log=log_line,.owns_callback=owned};
    assert(!activate(&h) && registered);
    struct dashborne_widget_view v={.width=1030,.height=458,.visible=1,.get_video_rect=area,
        .set_video_rect=place,.use_video_layout=layout,.action=button,.status=status};
    assert(create(&v)==-1);v.struct_size=sizeof(v);layout_ok=0;assert(create(&v)==-1);
    layout_ok=1;assert(!create(&v) && !strcmp(button,"Start"));
    check_action(&v);
    assert(!create(&v) && !strcmp(button,"Start"));
    struct dashborne_widget_view other=v;
    absent=1;click(&v);assert(!active);absent=0;
    click(&v);assert(active==&v && opens==1 && !strcmp(button,"Cancel"));
    assert(same_box(plane,(int[]){1040,12,210,456}));
    click(&other);assert(active==&v && opens==1);
    state=DB_AIRPLAY_WAIT;update(&v,1);update(&v,20000001);assert(!shows && !reads && active);
    state=DB_AIRPLAY_VIDEO;update(&v,20100001);update(&v,20300001);
    assert(shows==2 && !resizes && reads==2 && playback.stable==FIT_PORTRAIT);
    source_width=832;update(&v,20500001);assert(!resizes);
    source_width=176;update(&v,20700001);assert(!resizes); /* One noisy sample */
    source_width=832;update(&v,20900001);update(&v,21100001);
    assert(resizes==1 && same_box(plane,(int[]){652,12,988,456}));
    source_width=176;update(&v,21300001);update(&v,21500001);
    assert(resizes==2 && same_box(plane,(int[]){1040,12,210,456}) && opens==1 && !stops);
    source_width=1920;source_height=1080;update(&v,21700001);update(&v,21900001);
    assert(resizes==3 && same_box(plane,(int[]){740,12,810,456}));
    layer_available=0;click(&v);assert(resizes==4 && plane[2]==210 && opens==1);
    click(&v);assert(resizes==5 && plane[2]==988 && !stops);
    resize_failed=1;click(&v);assert(resizes==5 && plane[2]==988);resize_failed=0;
    update(&v,22100001);assert(same_box(plane,(int[]){652,12,988,456}));
    layer_available=1;source_width=176;source_height=384;
    update(&v,22300001);update(&v,22500001);assert(plane[2]==210);
    state=DB_AIRPLAY_DISCONNECTED;update(&v,22600001);assert(hides==1 && active);
    state=DB_AIRPLAY_VIDEO;update(&v,22800001);assert(active && opens==1);
    state=DB_AIRPLAY_DISCONNECTED;update(&v,23000001);update(&v,24900001);assert(active);
    update(&v,25000001);assert(!active && stops==1 && !strcmp(button,"Start"));
    click(&v);click(&v);assert(!active && stops==2); /* Cancel before connection */
    click(&v);state=DB_AIRPLAY_VIDEO;update(&v,26000001);
    state=DB_AIRPLAY_WAIT;update(&v,26100001);update(&v,30000001);assert(active);
    update(&v,36100001);assert(!active && stops==3);
    click(&v);shift=2;update(&v,37000001);assert(!active);shift=0;
    click(&v);v.editing=1;update(&v,37000002);assert(!active);v.editing=0;
    click(&v);v.visible=0;update(&v,37000003);assert(!active);v.visible=1;
    state=DB_AIRPLAY_VIDEO;click(&v);refuse=1;update(&v,37000004);assert(!active);refuse=0;
    click(&v);failed=1;stop(&v);assert(restoring && active==&v);failed=0;click(&v);assert(!active);
    click(&v);destroy(&v);assert(!active && stops==opens);
    v.width=250;click(&v);assert(plane[2]==210 && plane[3]==456);destroy(&v);
    v.width=770;click(&v);assert(plane[2]==210 && plane[3]==456);destroy(&v);
    v.width=510;click(&v);assert(plane[2]==510 && plane[3]==286);destroy(&v);
    assert(!active && stops==opens);
    assert(!deactivate() && !registered);
    puts("AirPlay: centered 4x2, rotated driver metadata, stable auto fit, fallback, phone stop, cleanup and old placements passed");
}
