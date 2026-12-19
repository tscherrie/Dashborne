#include "dashborne_widget.h"
#include "dashborne_airplay.h"
#include "fit.h"
static const struct dashborne_host *host;
static const struct dashborne_widgets *widgets;
static struct dashborne_widget_view *active;
static const struct dashborne_airplay *receiver;
static unsigned long long next_tick;
static int box[4],shown,registered,restoring;
static const struct dashborne_airplay *lookup(void) {
    extern void *dlopen(const char *,int),*dlsym(void *,const char *);
    extern int dlclose(void *);
    /* RTLD_NOLOAD: never activate another extension on the user's behalf.
       All live widget views are destroyed before the host unloads plugins. */
    void *lib=dlopen("/mnt/extsd/Dashborne/extensions/screen-mirroring/libextension.so",2|4);
    if(!lib)return 0;
    const struct dashborne_airplay *(*get)(void)=0;
    *(void **)(&get)=dlsym(lib,"dashborne_airplay_v1");
    const struct dashborne_airplay *api=get && host->owns_callback(host,(void *)get)?get():0;
    dlclose(lib);
    return api && api->version==1 && api->size>=sizeof(*api) && api->begin &&
        api->tick && api->end ? api:0;
}
static const char *shape(int width) {
    return width==250?"Phone portrait":width==510?"16:9 video":"Phone landscape";
}
static void label(struct dashborne_widget_view *v,const char *action,const char *status) {
    widgets->text(v->action,action);widgets->text(v->status,status);
}
static int create(struct dashborne_widget_view *v) {
    if(v->struct_size<sizeof(*v)||!v->get_video_rect||!v->set_video_rect)return -1;
    widgets->text(v->title,"AirPlay");label(v,"Start",shape(v->width));return 0;
}
static int bounds(struct dashborne_widget_view *v,int out[4]) {
    int area[4];
    return v->visible && !v->editing && v->get_video_rect(v,area) && fit_tile(v->width,area,out);
}
static void stop(struct dashborne_widget_view *v) {
    if(active!=v)return;
    v->set_video_rect(v,0);shown=0;
    if(receiver->end(v)) {
        if(!restoring)host->log(host,"airplay-tile: projection restoration pending");
        restoring=1;label(v,"Retry","Restore pending");return;
    }
    active=0;receiver=0;restoring=0;next_tick=0;
    label(v,"Start",shape(v->width));host->log(host,"airplay-tile: stopped");
}
static void update(struct dashborne_widget_view *v,unsigned long long now) {
    if(v!=active||restoring)return;
    int current[4];
    if(!bounds(v,current)){stop(v);return;}
    for(int i=0;i<4;++i)if(box[i]!=current[i]){stop(v);return;}
    if(now<next_tick)return;
    next_tick=now+100000;
    int state=receiver->tick(v);
    if(state==DB_AIRPLAY_VIDEO) {
        if(!v->set_video_rect(v,box)){stop(v);return;}
        if(shown)return;
        shown=1;label(v,"Stop",shape(v->width));
        host->log(host,"airplay-tile: video displayed");
    } else if(state==DB_AIRPLAY_WAIT) {
        if(shown){v->set_video_rect(v,0);shown=0;label(v,"Stop","Waiting for iPhone");}
    } else {
        stop(v);if(!active)label(v,"Start","AirPlay stopped");
    }
}
static void click(struct dashborne_widget_view *v) {
    if(v==active){stop(v);return;}
    if(active){label(v,"Start","Other tile active");return;}
    if(v->struct_size<sizeof(*v)||!v->get_video_rect||!v->set_video_rect)return;
    if(!bounds(v,box)){label(v,"Start","Show full tile first");return;}
    receiver=lookup();
    if(!receiver){label(v,"Start","Enable Screen Mirroring");return;}
    if(receiver->begin(v,box)){
        if(receiver->end(v)){active=v;restoring=1;label(v,"Retry","Restore pending");return;}
        receiver=0;label(v,"Start","Receiver unavailable");return;
    }
    active=v;shown=restoring=0;next_tick=0;
    label(v,"Stop","Waiting for iPhone");
}
static void destroy(struct dashborne_widget_view *v) {
    stop(v);
    /* A view can be recycled. Never keep its controls after destroy.
       The receiver retains its own pending restoration until cleanup. */
    if(v==active){active=0;receiver=0;restoring=0;}
}
static int activate(const struct dashborne_host *h) {
    if(!h || h->abi_version!=DASHBORNE_EXTENSION_ABI || h->struct_size<sizeof(*h) ||
       !h->owns_callback || !h->log || host)return -1;
    host=h;widgets=dashborne_widget_api();
    if(!widgets || !widgets->register_widget || !widgets->unregister_widget || !widgets->text)return -1;
    static const struct dashborne_widget tile={
        .abi_version=DASHBORNE_WIDGET_ABI,.struct_size=sizeof(tile),.id="airplay-tile",
        .title="AirPlay",.description="1x2 phone portrait, 2x2 video, 3x2 and up phone landscape.",
        .sizes=(1u<<DBW_1X2)|(1u<<DBW_2X2)|(1u<<DBW_3X2)|(1u<<DBW_4X2)|(1u<<DBW_5X2)|(1u<<DBW_6X2),
        .tab=DBW_SPECIAL,.category=1,.create=create,.update=update,.click=click,.destroy=destroy,.suspend=stop
    };
    registered=1;
    return widgets->register_widget(host,&tile);
}
static int deactivate(void) {
    if(active)stop(active);
    if(active || (registered && widgets->unregister_widget(host)))return -1;
    registered=0;host=0;widgets=0;return 0;
}
DASHBORNE_EXTENSION_EXPORT const struct dashborne_extension *dashborne_extension_v1(void) {
    static const struct dashborne_extension descriptor={DASHBORNE_EXTENSION_ABI,sizeof(descriptor),
        "airplay-tile",activate,deactivate};
    return &descriptor;
}
