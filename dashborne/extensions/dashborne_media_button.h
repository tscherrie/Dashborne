#ifndef DASHBORNE_MEDIA_BUTTON_H
#define DASHBORNE_MEDIA_BUTTON_H
#include "dashborne_widget.h"

/* Optional skin for use_video_layout(). Use the DASH's own settings buttons
   without copying artwork, changing the widget ABI or shrinking the touch
   target. Each plugin owns its bindings, never a pointer to a pooled view. */
#define DB_MEDIA_BLUE "dash/settings/btn_imex_bg_n.png"
#define DB_MEDIA_GRAPHITE "dash/settings/btn_imex_bg_p.png"
enum db_media_style { DB_MEDIA_CLEAR, DB_MEDIA_START, DB_MEDIA_CANCEL, DB_MEDIA_COMPACT };
struct db_media_rect { int x,y,w,h; };
static struct db_media_ui {
    void (*background)(void *,unsigned int);
    void (*fill)(void *,int,unsigned int);
    void (*color)(void *,int,unsigned int);
    void (*picture)(void *,int,const char *);
    void (*icon)(void *,const struct db_media_rect *);
} db_media;

static void db_media_bind(const struct dashborne_host *h) {
    extern int access(const char *,int);
    db_media=(struct db_media_ui){0};
    if(!h || !h->resolve || !h->ui_runtime ||
       access("/res/ui/" DB_MEDIA_BLUE,4) || access("/res/ui/" DB_MEDIA_GRAPHITE,4))return;
    struct db_media_ui ui;
#define DB_MEDIA_BIND(member,symbol) do { \
    *(void **)(&ui.member)=h->resolve(h->ui_runtime,symbol); \
    if(!ui.member)return; \
} while(0)
    DB_MEDIA_BIND(background,"_ZN6ZKBase18setBackgroundColorEj");
    DB_MEDIA_BIND(fill,"_ZN6ZKBase16setBgStatusColorEij");
    DB_MEDIA_BIND(color,"_ZN10ZKTextView18setTextStatusColorEij");
    DB_MEDIA_BIND(picture,"_ZN8ZKButton18setButtonStatusPicEiPKc");
    DB_MEDIA_BIND(icon,"_ZN8ZKButton15setIconPositionERK14LayoutPosition");
#undef DB_MEDIA_BIND
    db_media=ui;
}

static void db_media_button(struct dashborne_widget_view *view,enum db_media_style style) {
    if(!db_media.picture || !view || !view->action)return;
    void *b=view->action;
    int clear=style==DB_MEDIA_CLEAR,secondary=style==DB_MEDIA_CANCEL;
    int width=view->width<400?view->width-40:360;
    struct db_media_rect icon={0,26,width,100};
    if(style==DB_MEDIA_COMPACT)icon=(struct db_media_rect){0,0,174,50};
    if(clear)icon=(struct db_media_rect){0,0,0,0};
    db_media.icon(b,&icon);
    db_media.background(b,clear?0xff075391u:0u);
    for(int state=0;state<5;++state) {
        int down=state==1 || state==3;
        db_media.picture(b,state,clear?"":(down!=secondary?DB_MEDIA_GRAPHITE:DB_MEDIA_BLUE));
        db_media.fill(b,state,clear?(down?0xff032f59u:0xff075391u):0u);
        db_media.color(b,state,0xffffffffu);
    }
}
#endif
