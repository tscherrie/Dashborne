#include "dashborne_widget.h"
#include "dashborne_media_button.h"
#include "dashborne_airplay.h"
#include "layer.h"
static const struct dashborne_host *host;
static const struct dashborne_widgets *widgets;
static struct dashborne_widget_view *active;
static const struct dashborne_airplay *receiver;
static int registered,restoring;
static struct {
    int box[4],fit,shown,candidate,stable,manual,reported,report_count;
    unsigned long long next_tick,next_sample,lost_since,disconnected_since;
    struct layer_observation last;
} playback;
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
        api->tick && api->end && api->resize ? api:0;
}
static const char *hint(struct dashborne_widget_view *v) {
    return v->width<1030?"Use 4 x 2 for more room":"Rotate your iPhone to change the view";
}
static void label(struct dashborne_widget_view *v,const char *action,const char *status) {
    db_media_button(v,action[0]=='C'?DB_MEDIA_CANCEL:DB_MEDIA_START);
    widgets->text(v->action,action);widgets->text(v->status,status);
}
static int create(struct dashborne_widget_view *v) {
    if(v->struct_size<sizeof(*v) || !v->get_video_rect || !v->set_video_rect ||
       !v->use_video_layout || !v->use_video_layout(v))return -1;
    widgets->text(v->title,"");widgets->text(v->value,"AirPlay");
    label(v,"Start",hint(v));return 0;
}
static int bounds(struct dashborne_widget_view *v,int fit,int out[4]) {
    int area[4];
    return v->visible && !v->editing && v->get_video_rect(v,area) && fit_tile(fit,area,out);
}
static void stop(struct dashborne_widget_view *v) {
    if(active!=v)return;
    v->set_video_rect(v,0);playback.shown=0;
    if(receiver->end(v)) {
        if(!restoring)host->log(host,"airplay-tile: projection restoration pending");
        restoring=1;label(v,"Retry","Restore pending");return;
    }
    active=0;receiver=0;restoring=0;
    label(v,"Start",hint(v));host->log(host,"airplay-tile: stopped");
}
static int same_box(const int a[4],const int b[4]) {
    for(int i=0;i<4;++i)if(a[i]!=b[i])return 0;
    return 1;
}
static int resize(struct dashborne_widget_view *v,int fit) {
    if(fit==playback.fit)return 1;
    int old[4],next[4];
    if(!bounds(v,playback.fit,old) || !same_box(old,playback.box) || !bounds(v,fit,next)) {
        stop(v);return 0;
    }
    /* Retain the existing projection session and decoder generation. */
    if(receiver->resize(v,next))return 0;
    if(!v->set_video_rect(v,next)){stop(v);return 0;}
    for(int i=0;i<4;++i)playback.box[i]=next[i];
    playback.fit=fit;
    host->log(host,fit==FIT_PORTRAIT?"airplay-tile: portrait":
        fit==FIT_VIDEO?"airplay-tile: 16:9":"airplay-tile: landscape");
    return 1;
}
static int sample_layer(void) {
    extern int open(const char *,int,...),read(int,void *,unsigned int),close(int);
    extern int snprintf(char *,__SIZE_TYPE__,const char *,...);
    char data[4097];
    int fd=open("/sys/class/disp/disp/attr/sys",0);
    int n=fd<0?-1:read(fd,data,sizeof(data)-1);
    if(fd>=0)close(fd);
    if(n<=0 || n>4096) {
        if(!playback.reported)host->log(host,"airplay-tile: layer status unavailable");
        playback.reported=1;return FIT_UNKNOWN;
    }
    data[n]=0;
    struct layer_observation obs={0},last=playback.last;
    int fit=read_layers(data,playback.box,&obs);
    if(playback.report_count<16 && (!playback.reported || obs.crop.width!=last.crop.width ||
       obs.crop.height!=last.crop.height || obs.matched!=last.matched ||
       obs.buffer.width!=last.buffer.width || obs.buffer.height!=last.buffer.height)) {
        char message[160];
        snprintf(message,sizeof(message),"airplay-tile: source %dx%d buffer %dx%d frame %d,%d %dx%d match %d",
            obs.crop.width,obs.crop.height,obs.buffer.width,obs.buffer.height,
            obs.frame[0],obs.frame[1],obs.frame[2],obs.frame[3],obs.matched);
        host->log(host,message);playback.last=obs;playback.reported=1;++playback.report_count;
    }
    return fit;
}
static void follow_phone(struct dashborne_widget_view *v,unsigned long long now) {
    if(now<playback.next_sample)return;
    playback.next_sample=now+200000;
    int fit=sample_layer();
    if(!fit || fit!=playback.candidate){playback.candidate=fit;return;}
    /* Two consistent samples avoid resizing during a decoder transition.
       A manual fallback lasts until a real change in source shape. */
    if(fit!=playback.stable) {
        playback.stable=fit;playback.manual=0;
    }
    if(!playback.manual)resize(v,fit);
}
static void update(struct dashborne_widget_view *v,unsigned long long now) {
    if(v!=active || restoring)return;
    int current[4];
    if(!bounds(v,playback.fit,current) || !same_box(playback.box,current)) {
        host->log(host,"airplay-tile: tile moved or hidden");stop(v);return;
    }
    if(now<playback.next_tick)return;
    playback.next_tick=now+100000;
    int state=receiver->tick(v);
    if(state==DB_AIRPLAY_VIDEO) {
        if(!v->set_video_rect(v,playback.box)){stop(v);return;}
        playback.lost_since=playback.disconnected_since=0;
        if(!playback.shown) {
            playback.shown=1;host->log(host,"airplay-tile: video displayed");
        }
        follow_phone(v,now);
    } else if(state==DB_AIRPLAY_WAIT || state==DB_AIRPLAY_DISCONNECTED) {
        if(playback.shown) {
            v->set_video_rect(v,0);playback.shown=0;playback.candidate=0;
            playback.lost_since=now;label(v,"Cancel","Waiting for iPhone");
        }
        if(state==DB_AIRPLAY_DISCONNECTED) {
            if(!playback.disconnected_since)playback.disconnected_since=now;
        } else playback.disconnected_since=0;
        /* Never time out a first connection. Allow a short handover during
           rotation, and a longer decoder restart if the link is still up. */
        if((playback.disconnected_since && now-playback.disconnected_since>=2000000) ||
           (playback.lost_since && now-playback.lost_since>=10000000)) {
            host->log(host,"airplay-tile: sender ended");stop(v);
        }
    } else {
        stop(v);if(!active)label(v,"Start","AirPlay stopped");
    }
}
static void click(struct dashborne_widget_view *v) {
    if(v==active) {
        if(!playback.shown || restoring){stop(v);return;}
        if(resize(v,playback.fit==FIT_PORTRAIT?FIT_LANDSCAPE:FIT_PORTRAIT))
            playback.manual=1;
        return;
    }
    if(active){label(v,"Start","Other tile active");return;}
    if(v->struct_size<sizeof(*v) || !v->get_video_rect || !v->set_video_rect)return;
    /* Old saved placements keep their original initial fit and grid cells. */
    playback=(__typeof__(playback)){.fit=v->width==510?FIT_VIDEO:
        v->width>1030?FIT_LANDSCAPE:FIT_PORTRAIT};
    if(!bounds(v,playback.fit,playback.box)){label(v,"Start","Show full tile first");return;}
    receiver=lookup();
    if(!receiver){label(v,"Start","Enable Screen Mirroring");return;}
    if(receiver->begin(v,playback.box)){
        if(receiver->end(v)){active=v;restoring=1;label(v,"Retry","Restore pending");return;}
        receiver=0;label(v,"Start","Receiver unavailable");return;
    }
    active=v;restoring=0;
    label(v,"Cancel",v->width<400?"Waiting for iPhone":"Select the DASH in Screen Mirroring on your iPhone");
}
static void destroy(struct dashborne_widget_view *v) {
    stop(v);
    db_media_button(v,DB_MEDIA_CLEAR);
    /* A view can be recycled. Never keep its controls after destroy.
       The receiver retains its own pending restoration until cleanup. */
    if(v==active){active=0;receiver=0;restoring=0;}
}
static int activate(const struct dashborne_host *h) {
    if(!h || h->abi_version!=DASHBORNE_EXTENSION_ABI || h->struct_size<sizeof(*h) ||
       !h->owns_callback || !h->log || host)return -1;
    host=h;widgets=dashborne_widget_api();
    db_media_bind(h);
    if(!widgets || !widgets->register_widget || !widgets->unregister_widget || !widgets->text)return -1;
    static const struct dashborne_widget tile={
        .abi_version=DASHBORNE_WIDGET_ABI,.struct_size=sizeof(tile),.id="airplay-tile",
        .title="AirPlay",.description="4 x 2 for portrait and landscape. Stop mirroring on your iPhone.",
        .sizes=1u<<DBW_4X2,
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
