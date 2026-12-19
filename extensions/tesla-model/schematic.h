#ifndef TM_SCHEMATIC_H
#define TM_SCHEMATIC_H
/* Original overhead drawing for cards without a model pack. The native canvas
   clips all rectangles during page transitions. No bitmap cache or file I/O. */
static const unsigned int finishes[]={0xd7e4ed,0x6098d4,0xe65e63,0x65b4a8,0x939eaf};
enum { FINISH_COUNT=sizeof(finishes)/sizeof(finishes[0]) };
struct sketch {void *surface;int ox,oy,scale;unsigned int paint;};
static void box(struct sketch *p,unsigned int color,int x,int y,int w,int h) {
    int x1=x*p->scale/1000,y1=y*p->scale/1000;
    int x2=(x+w)*p->scale/1000,y2=(y+h)*p->scale/1000;
    if(x1>=x2 || y1>=y2)return;
    if(color!=p->paint){brush(p->surface,0xff000000u|color);p->paint=color;}
    fill_box(p->surface,p->ox+x1,p->oy+y1,x2-x1,y2-y1);
}
/* Horizontal sections of a symmetric body. The first two columns are the
   vertical edges in a 256 by 224 view and the third is the half-width. */
struct band {unsigned char y,end,radius;};
static void shape(struct sketch *p,unsigned int color,const struct band *b) {
    for(;b->radius;++b)box(p,color,128-b->radius,b->y,2*b->radius,b->end-b->y);
}
static void draw_schematic(void *surface,int width,int height,int variant,const struct tm_scene *scene) {
    int scale=width*1000/256;
    if(height*1000/224<scale)scale=height*1000/224;
    if(scale<1)return;
    struct sketch pen={surface,(width-256*scale/1000)/2,(height-224*scale/1000)/2,scale,0};
    struct sketch *p=&pen;
    const struct tm_reading *r=&scene->data;
    int gear=r->connected && r->gear>=TM_PARK && r->gear<=TM_DRIVE?r->gear:TM_UNKNOWN;
    unsigned int paint=finishes[(unsigned int)variant%FINISH_COUNT];
    unsigned int edge=mix(0x131c2a,paint,95),shine=mix(paint,0xfafcff,126);
    const unsigned int dark=0x121e2a,glass=0x283b50;
    if(gear==TM_DRIVE || gear==TM_REVERSE) {
        /* tm_step integrates travel in either direction, holding at rest. */
        int offset=(int)(scene->road_phase*48u/1000000u);
        for(int y=offset-48;y<224;y+=48) {
            int top=y<0?0:y,bottom=y+26>224?224:y+26;
            if(bottom>top) {
                box(p,0x84909e,42,top,3,bottom-top);
                box(p,0x84909e,211,top,3,bottom-top);
            }
        }
    }
    static const struct band outline[]={
        {17,18,15},{18,20,24},{20,22,30},{22,25,34},{25,29,37},{29,34,39},
        {34,43,41},{43,58,42},{58,170,43},{170,188,42},{188,196,40},{196,201,37},
        {201,204,33},{204,206,27},{206,207,21},{0}};
    static const struct band body[]={
        {19,20,15},{20,22,23},{22,24,29},{24,27,33},{27,31,36},{31,36,37},
        {36,44,39},{44,58,40},{58,170,41},{170,187,40},{187,195,38},{195,199,35},
        {199,202,31},{202,204,26},{204,205,20},{0}};
    static const struct band glazing[]={
        {62,63,12},{63,64,20},{64,66,26},{66,69,31},{69,75,35},{75,142,36},
        {142,156,35},{156,166,33},{166,173,30},{173,177,26},{177,179,21},{179,180,14},{0}};
    static const struct band roof[]={
        {87,88,19},{88,90,25},{90,95,28},{95,149,29},{149,155,27},{155,158,23},{158,159,16},{0}};
    shape(p,edge,outline);shape(p,paint,body);
    box(p,shine,110,21,36,1);box(p,edge,107,199,42,2);
    shape(p,dark,glazing);shape(p,glass,roof);
    box(p,0x43576b,107,66,42,2);box(p,0x354a60,101,68,54,5);
    box(p,glass,98,73,60,6);box(p,glass,101,79,54,4);
    box(p,0x32475e,104,91,48,4);box(p,0x42566b,104,168,48,2);
    box(p,glass,107,170,42,5);
    for(int right=0;right<=1;++right) {
        /* Reflections, wheel arches, mirrors, panel lines and unlit lenses. */
#define PAIR(c,x,y,w,h) box(p,c,right?256-(x)-(w):(x),y,w,h)
        PAIR(dark,84,45,3,23);PAIR(dark,84,153,3,24);
        PAIR(shine,88,56,2,97);PAIR(edge,92,118,7,2);
        PAIR(edge,76,78,14,5);PAIR(edge,76,82,7,3);PAIR(paint,77,77,12,4);
        PAIR(shine,78,77,8,1);PAIR(shine,96,41,2,21);
        PAIR(shine,98,36,2,6);PAIR(shine,99,154,2,12);
        PAIR(edge,95,30,15,3);PAIR(edge,92,33,8,3);PAIR(edge,91,36,4,4);
        PAIR(0xa7c6d8,96,31,12,1);PAIR(0xa7c6d8,93,34,5,1);
        PAIR(0x762b3a,91,185,4,6);PAIR(0x762b3a,93,190,18,3);
        PAIR(0xb45860,94,190,15,1);PAIR(shine,91,147,2,15);
#undef PAIR
    }
    /* No connection (or an invalid sample) is a dash, never an inferred P. */
    static const unsigned char letters[][7]={
        {0,0,0,14,0,0,0},{30,17,17,30,16,16,16},{30,17,17,30,20,18,17},
        {17,25,25,21,19,19,17},{30,17,17,17,17,17,30}};
    for(int row=0;row<7;row++)for(int x=0;x<5;x++)
        if(letters[gear][row]&(16>>x))box(p,gear?0xf5fbff:0x9fafbe,118+x*4,107+row*4,4,4);
}
#endif
