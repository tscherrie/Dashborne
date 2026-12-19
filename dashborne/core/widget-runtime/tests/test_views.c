#include <assert.h>
#include <limits.h>
#include <stddef.h>
static int december;
int widget_is_december(void){return december;}
#include <stdio.h>
#include <string.h>
#include "../views.c"
_Static_assert(offsetof(struct dashborne_widget_view,get_video_rect)==
               offsetof(struct dashborne_widget_view,user)+sizeof(void *),"keep the ABI 1 view prefix");
_Static_assert(sizeof(struct dashborne_widgets)==8+4*sizeof(void *),"keep the ABI 1 service table");
struct widget_provider providers[PROVIDERS];
const struct widget_geometry widget_sizes[8]={{1,1,0,250,224},{2,1,2,510,224},{1,2,4,250,458},{2,2,5,510,458},{3,2,13,770,458},{4,2,14,1030,458},{5,2,15,1290,458},{6,2,16,1550,458}};
const struct widget_provider *provider_for(unsigned int s){return s==0x212?&providers[0]:0;}
struct control {void **table;int id,shown;struct rect rect,icon_rect;void *parent;char text[100];};
static struct control controls[36][8],pages[3],stock[3];
static unsigned char grids[3][80];
static int current,creates,destroys,updates,draws,clicks,delegations,lookup_calls,deactivations,parse_fail;
static void *tables[13],*native_video_table[13],*shown_grid;
static int parsing_video,video_creations,wrong_video_type,invalid_button,reject_position,fail_create;
static struct rect parsed_video;
static void *get_parent(void *p){return ((struct control *)p)->parent;}
static void *lookup(void *p,int id) {
    int i=(id-610000)/16,j=(id-610000)%16;
    if(i<0 || i>=36 || j<0 || j>7 || controls[i][j].parent!=p)return 0;
    return &controls[i][j];
}
static void visibility(void *p,int b){((struct control *)p)->shown=b;}
static int shown(void *p){return ((struct control *)p)->shown;}
static int id(void *p){return ((struct control *)p)->id;}
static void caption(void *p,const char *s){snprintf(((struct control *)p)->text,100,"%s",s);}
static void font_size(void *p,unsigned int n){assert(p && n>=16 && n<=46);}
static int can_touch;
static unsigned int action_color;
static void touch(void *p,int enabled){assert(p);can_touch=enabled;}
static void color(void *p,unsigned int value){assert(p);action_color=value;}
static int original_count(void *e,int t){(void)e;(void)t;return 2;}
static void geometry(void *p,const struct rect *r){((struct control *)p)->rect=*r;}
static void icon_geometry(void *p,const struct rect *r){((struct control *)p)->icon_rect=*r;}
static void listen(void *p,void *a){(void)p;(void)a;}
static void ctor(void *p,int n){(void)p;(void)n;}
static void reader_init(void *p){(void)p;}
static void dtor(void *p){(void)p;}
static int parse(void *r,const char *a,const char *b,void *j,int n) {
    (void)r;(void)j;(void)n;int v;
    assert(b==a+strlen(a) && sscanf(strstr(a,"\"id\":"),"\"id\":%d",&v)==1);
    current=(v-610000)/16;parsing_video=(v-610000)%16==7;
    if(parsing_video) {
        assert(strstr(a,"\"videoview__widget\"") && strstr(a,"\"visible\":false") && strstr(a,"\"touchable\":false"));
        int end=0;
        const char *pos=strstr(a,"\"left\"");
        assert(pos && sscanf(pos,"\"left\":%d,\"top\":%d,\"width\":%d,\"height\":%d}}}%n",
               &parsed_video.x,&parsed_video.y,&parsed_video.w,&parsed_video.h,&end)==4 && pos+end==b);
    }
    return !parse_fail;
}
static void controls_parse(void *p,const void *j) {
    (void)j;
    if(parsing_video) {
        assert(p==&controls[current][0]);++video_creations;
        controls[current][7]=(struct control){.table=(wrong_video_type?tables:native_video_table)+2,
            .id=610007+current*16,.parent=p,.rect=parsed_video};
    } else for(int i=0;i<7;++i)controls[current][i]=(struct control){.table=tables+2,.id=610000+current*16+i,.parent=p};
}
static void init_base(void *p){memset(p,0,80);}
static void ui_base(void *p,const void *ui){(void)p;(void)ui;}
static void editable(void *p,int e){((unsigned char *)p)[20]=e;}
static void activate_grid(void *g,void *p,const struct layout *l) {
    struct view *v=native_view(p);assert(v && v->grid==g);
    memcpy(v->native.bytes+36,l,16);visibility(v->public.window,1);
    geometry(v->public.window,&(struct rect){l->x*260,l->y*234+11,v->public.width,v->public.height});
}
static void deactivate_grid(void *g,unsigned short i){(void)g;(void)i;++deactivations;}
static void *stock_factory(void *g,const struct layout *l,int e){(void)g;(void)l;(void)e;++delegations;return (void *)5;}
static void *stock_lookup(void *g,int n){(void)g;(void)n;++lookup_calls;return (void *)6;}
static void *get_theme(void){return 0;}
static void test_native_table(void) {
    void *src[26];
    for(int i=0;i<26;++i)src[i]=&src[i];
    native_widget_table(src,0);assert(native_table[12]==(void *)apply_theme);
    assert(native_table[21]==src[21] && native_table[22]==(void *)alpha);
    native_widget_table(src,1);assert(native_table[12]==(void *)apply_theme);
    assert(native_table[21]==(void *)noop && native_table[22]==src[22] && native_table[23]==(void *)alpha);
    assert(native_table[24]==(void *)noop && native_table[25]==(void *)noop);
}
static unsigned int frames[5],foreground[4];
static void frame_picture(void *button,int state,const char *path) {
    assert(button==views[0].button && (state==0 || state==1 || state==4));
    /* The fixture contains 32-bit ARM resource references. It never
       dereferences these synthetic values on a 64-bit test host. */
    frames[state]=(unsigned int)(uintptr)path;
}
static unsigned int fills[5],legends[5];
static void button_fill(void *control,int state,unsigned int color) {
    assert(control && state>=0 && state<5);fills[state]=color;
}
static void button_legend(void *control,int state,unsigned int color) {
    assert(control && state>=0 && state<5);legends[state]=color;
}
static void frame_color(void *control,int state,unsigned int color) {
    if(control==views[0].public.value)foreground[state]=color;
    else if(control==views[0].public.title)foreground[2]=color;
    else {assert(control==views[0].public.status);foreground[3]=color;}
}
static void test_theme(void) {
    unsigned int theme_data[144];
    for(unsigned i=0;i<144;++i)theme_data[i]=i*4;
    button_picture=frame_picture;text_color=frame_color;
    const unsigned int expected[2][8]={{0x5c,0x7c,0x6c,0x1a4,0x1b0,0x1bc,0x1c8,0x1d4},
                                        {0x64,0x84,0x74,0x1ac,0x1b8,0x1c4,0x1d0,0x1dc}};
    struct view *v=&views[0];v->button=&controls[0][1];
    v->public.window=&controls[0][0];v->public.title=&controls[0][3];
    v->public.value=&controls[0][4];v->public.status=&controls[0][5];
    for(december=0;december<2;++december)for(int s=0;s<8;++s) {
        v->public.width=widget_sizes[s].width;v->public.height=widget_sizes[s].height;
        apply_theme(v->native.bytes,theme_data);
        unsigned int start=expected[december][s],primary=december?0x224:0x20c;
        assert(frames[0]==start && frames[1]==start+4 && frames[4]==start+(s<3?12:8));
        assert(foreground[0]==primary && foreground[1]==primary+4);
        assert(foreground[2]==primary+8 && foreground[3]==primary+8);
    }
    *v=(struct view){0};december=0;
}
static void original_draw(void *c,void *s){(void)c;(void)s;}
static void dirty(void *c,const struct rect *r){(void)c;(void)r;}
static int on_create(struct dashborne_widget_view *v) {
    assert(!v->user);v->user=(void *)7;++creates;
    if(fail_create) {
        int rect[4];assert(v->get_video_rect(v,rect) && v->set_video_rect(v,rect));return -1;
    }
    return 0;
}
static void on_suspend(struct dashborne_widget_view *v) {
    if(v->set_video_rect) {
        int r[4]={382,65,226,350};
        assert(!shown(&controls[v->instance][7]));
        assert(!v->set_video_rect(v,r) && !v->get_video_rect(v,r) && v->set_video_rect(v,0));
    }
}
static void on_destroy(struct dashborne_widget_view *v){assert(v->user==(void *)7);on_suspend(v);++destroys;}
static void on_update(struct dashborne_widget_view *v,unsigned long long n){(void)n;assert(v->user==(void *)7);++updates;}
static void on_draw(struct dashborne_widget_view *v,void *c){(void)c;assert(v->user==(void *)7);++draws;}
static void on_click(struct dashborne_widget_view *v){assert(v->user==(void *)7);++clicks;}
int memory_prepare(struct memory_edit *e,void *p,const void *a,const void *b,unsigned int n){(void)e;(void)p;(void)a;(void)b;assert(n==4);return 0;}
int memory_apply(struct memory_edit *e){(void)e;return 0;}
int memory_restore(struct memory_edit *e){(void)e;return 0;}
static void *book_instance(void){return grids;}
static void *current_grid(void *book){assert(book==grids);return shown_grid;}
static const struct rect *relative(void *p){return &((struct control *)p)->rect;}
static struct rect absolute(void *p) {
    struct rect r=*relative(p);
    for(p=get_parent(p);p;p=get_parent(p)) {r.x+=relative(p)->x;r.y+=relative(p)->y;}
    return r;
}
static int valid(void *p){return p!=0;}
static int button_disabled(void *p){assert(p);return invalid_button;}
static void opacity(void *p,unsigned char a){(void)p;(void)a;}
static void place_video(void *p,const struct rect *r){assert(!shown(p));if(!reject_position)geometry(p,r);}
static int missing_api,api_index,unavailable;
static void report(const struct dashborne_host *h,const char *s){(void)h;assert(strstr(s,"unavailable"));++unavailable;}
static void *resolve_video(void *h,const char *s) {
    (void)h;if(++api_index==missing_api)return 0;
    if(!strcmp(s,"_ZN10WidgetBook8instanceEv"))return (void *)book_instance;
    if(!strcmp(s,"_ZNK10WidgetBook13getActiveGridEv"))return (void *)current_grid;
    if(!strcmp(s,"_ZNK6ZKBase11getPositionEv"))return (void *)relative;
    if(!strcmp(s,"_ZNK6ZKBase19getAbsolutePositionEv"))return (void *)absolute;
    if(!strcmp(s,"_ZNK6ZKBase10isWndValidEv"))return (void *)valid;
    if(!strcmp(s,"_ZNK6ZKBase9isInvalidEv"))return (void *)button_disabled;
    if(!strcmp(s,"_ZN11ZKVideoView11setPositionERK14LayoutPosition"))return (void *)place_video;
    if(!strcmp(s,"_ZN6ZKBase12setTouchableEb"))return (void *)touch;
    if(!strcmp(s,"_ZN6ZKBase18setBackgroundColorEj"))return (void *)color;
    if(!strcmp(s,"_ZN11ZKVideoView6onDrawEP8ZKCanvas"))return (void *)original_draw;
    assert(!strcmp(s,"_ZTV11ZKVideoView"));return native_video_table;
}
static void test_video(struct layout l) {
    background_status=button_fill;text_color=button_legend;
    const struct dashborne_host h={.log=report,.resolve=resolve_video};
    memset(controls,0,sizeof(controls));set_alpha=opacity;
    bind_video(&h);assert(!video_table && unavailable==1);
    native_video_table[10]=(void *)original_draw;
    for(missing_api=1;missing_api<=11;++missing_api) {
        if(missing_api==8 || missing_api==9)continue; /* Optional layout */
        api_index=0;bind_video(&h);assert(!video_table);
    }
    missing_api=0;bind_video(&h);assert(video_table && unavailable==10);
    struct control root={.shown=1,.rect={0,0,1920,480}};
    struct control viewport={.shown=1,.rect={370,0,1550,480},.parent=&root};
    for(int i=0;i<3;++i) {
        pages[i].parent=&viewport;pages[i].rect=(struct rect){0,0,1550,480};
    }
    shown_grid=grids[0];
    int r[4]={0};
    struct dashborne_widget_view fake={0};
    assert(!get_video_rect(&fake,r) && !set_video_rect(&fake,0));
    for(int size=0;size<8;++size) {
        const struct widget_geometry *g=&widget_sizes[size];
        l.type=g->type;l.x=6-g->columns;
        struct view *v=native_view(activate_widget(grids[0],&l,0));assert(v==views);
        struct dashborne_widget_view *w=&v->public;
        assert(w->struct_size==sizeof(*w) && w->get_video_rect && w->set_video_rect);
        assert(!w->get_video_rect(w,r) && !shown(&controls[0][7]));
        views_tick(600000);
        if(size<DBW_1X2) {
            assert(!w->get_video_rect(w,r) && !w->set_video_rect(w,r));
            assert(w->set_video_rect(w,0) && !video_creations);
        } else {
            assert(w->get_video_rect(w,r));
            assert(r[0]==382+l.x*260 && r[1]==65 && r[2]==g->width-24 && r[3]==350);
            assert(w->set_video_rect(w,r) && shown(v->video) && video_creations==1);
            assert(same_rect(*relative(v->video),(struct rect){12,54,g->width-24,350}));
            assert(w->set_video_rect(w,0) && !shown(v->video));
            const int portrait[]={r[0]+(r[2]-160)/2,65,160,350};
            assert(w->set_video_rect(w,portrait) && shown(v->video));
            assert(same_rect(absolute(v->video),(struct rect){portrait[0],65,160,350}));
            if(size==DBW_4X2) {
                assert(w->use_video_layout && !w->use_video_layout(w)); /* Playing */
                assert(w->set_video_rect(w,0) && w->use_video_layout(w));
                assert(action_color==0xff075391u);
                for(int k=0;k<5;++k){
                    assert(fills[k]==((k==1 || k==3)?0xff032f59u:0xff075391u));
                    assert(legends[k]==0xffffffffu);
                }
                assert(same_rect(*relative(w->action),(struct rect){335,153,360,152}));
                assert(w->get_video_rect(w,r));
                assert(same_rect(absolute(w->window),(struct rect){r[0],r[1],r[2],r[3]}));
                assert(r[2]==1030 && r[3]==458);
                const int upright[]={r[0]+410,12,210,456},wide[]={r[0]+22,12,988,456};
                assert(!w->set_video_rect(w,(int[]){r[0]-1,12,1030,456}));
                assert(w->set_video_rect(w,upright) && can_touch);
                views_tick(610000);
                assert(!shown(w->value) && !shown(w->title) && !shown(w->status) && !shown(w->action));
                assert(!views_click(w->action) && views_click(v->video));
                assert(w->set_video_rect(w,wide) && !shown(w->action));
                assert(same_rect(absolute(v->video),(struct rect){r[0]+22,12,988,456}));
                assert(w->set_video_rect(w,0) && !views_click(v->video));
                assert(shown(w->action) && shown(w->value) && shown(w->status) && views_click(w->action));
                assert(w->set_video_rect(w,upright));pages[0].rect.y=1;
                assert(!views_click(v->video) && !shown(v->video));pages[0].rect.y=0;
                assert(w->set_video_rect(w,upright));
            } else if(size==DBW_5X2) {
                assert(!v->video_layout && !can_touch && action_color==2237484);
                for(int k=0;k<5;++k)assert(!fills[k] && legends[k]==(k?0u:0xffe0e2eau));
                assert(shown(w->action) && !views_click(v->video));
                assert(same_rect(*relative(w->action),(struct rect){1166,12,108,36}));
            }
        }
        /* Native view reuse can precede the next tick and destroy callback. */
        if(size<DBW_6X2)visibility(w->window,0);
    }
    struct view *v=views;struct dashborne_widget_view *w=&v->public;
    const int bad[][4]={{381,65,1,1},{382,64,1,1},{382,65,1527,350},{382,65,1526,351},
        {382,65,0,1},{382,65,1,-1},{INT_MAX,65,1,1},{382,65,INT_MAX,1},{382,INT_MIN,1,1}};
    for(unsigned int i=0;i<sizeof(bad)/sizeof(*bad);++i) {
        assert(w->set_video_rect(w,r) && !w->set_video_rect(w,bad[i]) && !shown(v->video));
    }
    assert(w->set_video_rect(w,r));reject_position=1;
    assert(!w->set_video_rect(w,(int[]){382,65,2,2}) && !shown(v->video));reject_position=0;
#define CHECK_LOSS(change,restore) do { \
    assert(w->set_video_rect(w,r));change;views_tick(700000); \
    assert(!shown(v->video) && !w->get_video_rect(w,r) && !w->set_video_rect(w,r)); \
    restore;views_tick(710000);assert(!shown(v->video) && w->get_video_rect(w,r)); \
}while(0)
    CHECK_LOSS(shown_grid=grids[1],shown_grid=grids[0]);
    CHECK_LOSS(pages[0].rect.y=1,pages[0].rect.y=0);
    CHECK_LOSS(pages[0].shown=0,pages[0].shown=1);
    CHECK_LOSS(root.shown=0,root.shown=1);
    CHECK_LOSS(viewport.rect.w=1549,viewport.rect.w=1550);
    CHECK_LOSS(root.rect.x=1,root.rect.x=0);
    CHECK_LOSS(root.rect.x=INT_MAX,root.rect.x=0);
    CHECK_LOSS(v->native.bytes[20]=1,v->native.bytes[20]=0);
    CHECK_LOSS(invalid_button=1,invalid_button=0);
    CHECK_LOSS(alpha(v->native.bytes,100),alpha(v->native.bytes,255));
    CHECK_LOSS(views_pause(1),views_pause(0));
#undef CHECK_LOSS
    assert(w->set_video_rect(w,r));
    controls[0][7].rect.x++;views_tick(720000);assert(!shown(v->video));
    assert(w->set_video_rect(w,r));visibility(w->window,0);views_tick(730000);
    assert(!shown(v->video) && !w->set_video_rect(w,r));
    fail_create=1;assert(activate_widget(grids[0],&l,0));views_tick(740000);fail_create=0;
    assert(v->failed && !shown(v->video) && !w->get_video_rect(w,r));
    for(int i=1;i<=2;++i) {
        shown_grid=grids[i];struct view *other=native_view(activate_widget(grids[i],&l,0));assert(other);
        views_tick(750000);assert(get_video_rect(&other->public,r));
        parse_fail=i==1;wrong_video_type=i==2;
        assert(!set_video_rect(&other->public,r) && !shown(&controls[i][7]));
        parse_fail=wrong_video_type=0;assert(!set_video_rect(&other->public,r));
    }
    shown_grid=grids[0];visibility(w->window,0);
    assert(activate_widget(grids[0],&l,0));views_tick(760000);
    assert(w->set_video_rect(w,r));assert(!views_detach() && !shown(&controls[0][7]));
    assert(!get_video_rect(w,r) && !set_video_rect(w,r) && creates==destroys);
    puts("Widget video: lazy native child, six two-row sizes, nested clipping, slide/edit gating, malformed bounds, reuse, pause and teardown passed");
}
int main(void) {
    test_native_table();test_theme();
    const struct dashborne_host h={0};
    const struct dashborne_widget w={.create=on_create,.destroy=on_destroy,.suspend=on_suspend,.update=on_update,.draw=on_draw,.click=on_click,.title="Test"};
    providers[0]=(struct widget_provider){&h,&w,0x212};
    parent=get_parent;find=lookup;visible=visibility;is_visible=shown;get_id=id;text=caption;listener=listen;
    set_position=geometry;set_icon_position=icon_geometry;text_size=font_size;json_ctor=ctor;json_dtor=reader_dtor=dtor;reader_ctor=reader_init;json_parse=parse;parse_controls=controls_parse;
    base_ctor=init_base;set_ui=ui_base;set_editable=editable;grid_activate=activate_grid;grid_deactivate=deactivate_grid;cpp_delete=dtor;
    factory=stock_factory;button_lookup=stock_lookup;theme=get_theme;invalidate=dirty;base_draw=original_draw;text_table=tables;
    for(int i=0;i<3;++i){pages[i].shown=1;stock[i].parent=&pages[i];void *p=&stock[i];memcpy(grids[i]+40,&p,sizeof(p));}
    unsigned short source=0x212;struct layout l={.id=42,.begin=&source,.end=&source+1,.capacity=&source+1};
    views_activity((void *)9);views_pause(0);
    for(int size=0;size<8;++size) {
        l.type=widget_sizes[size].type;
        for(int page=0;page<3;++page) {
            void *p=activate_widget(grids[page],&l,0);assert(p);
            struct view *v=native_view(p);assert(parent(v->public.window)==&pages[page]);
            assert(v->public.width==widget_sizes[size].width && v->public.height==widget_sizes[size].height);
            assert(((struct control *)v->public.canvas)->rect.w==v->public.width-24);
            struct control *frame=v->button;
            assert(frame->icon_rect.x==0 && frame->icon_rect.y==0 && frame->icon_rect.w==v->public.width && frame->icon_rect.h==v->public.height);
            assert(get_by_button(grids[page],id(v->button))==p);
            /* A newly reassigned window cannot draw the retired provider. */
            int old_draws=draws;render(v->public.canvas,0);assert(draws==old_draws);
            views_tick(100000);render(v->public.canvas,0);assert(draws==old_draws+1);
            assert(views_click(v->public.action));v->native.bytes[20]=1;views_tick(200000);assert(!views_click(v->public.action));
            assert(!shown(v->public.action));v->native.bytes[20]=0;
        }
        for(int i=0;i<36;++i)if(views[i].initialized)visibility(views[i].public.window,0);
    }
    source=0x201;assert(activate_widget(grids[0],&l,0)==(void *)5 && delegations==1);
    assert(get_by_button(grids[0],99)==(void *)6 && lookup_calls==1);
    december=1;
    source=0x211;assert(activate_widget(grids[0],&l,0)==(void *)5 && delegations==2);
    source=0x212;l.type=16;l.x=1;assert(!activate_widget(grids[0],&l,0));l.x=0;
    struct view *v=native_view(activate_widget(grids[0],&l,0));assert(v);views_tick(300000);
    unsigned char native_video[80]={0},edit[80]={0};int video_type=13;memcpy(native_video+36,&video_type,4);
    void *mix[]={v->native.bytes,native_video};void *begin=mix,*end=mix+2,*grid=grids[0];
    memcpy(grids[0]+24,&begin,sizeof(begin));memcpy(grids[0]+24+sizeof(void *),&end,sizeof(end));memcpy(edit+48,&grid,sizeof(grid));
    stock_count=original_count;assert(video_layout(grid)==native_video);assert(count_stock(edit,16)==1 && count_stock(edit,13)==2);
    int before=updates;views_pause(1);views_tick(400000);assert(updates==before && !views_click(v->public.action));
    views_pause(0);views_tick(500000);assert(updates>before);
    assert(!views_detach() && creates==destroys && deactivations==3);
    assert(clicks==24 && !views_cleanup());
    test_video(l);
    puts("Widget views: 8 sizes with matching frame bounds, three page parents, native delegation, independent instances, no stale frame, edit gating, pause and teardown passed");
}
