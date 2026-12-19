#ifndef AIRPLAY_TILE_LAYER_H
#define AIRPLAY_TILE_LAYER_H
#include "fit.h"
/* A display layer has independent source (crop) and destination (frame)
   rectangles. Only trust the enabled video buffer actually in our tile.
   This reads geometry, never maps a buffer or samples a phone image. */
struct layer_size { int width,height; };
struct layer_observation {
    struct layer_size crop,buffer;
    int frame[4],matched;
};
static int source_fit(int w,int h) {
    if(w<64 || h<64 || w>4096 || h>4096)return FIT_UNKNOWN;
    /* Reject the very wide 1888x384 transport and ambiguous square layers. */
    if(w*100>=h*39 && w*100<=h*60)return FIT_PORTRAIT;
    if(w*100>=h*168 && w*100<=h*188)return FIT_VIDEO;
    if(w*100>=h*190 && w*100<=h*250)return FIT_LANDSCAPE;
    return FIT_UNKNOWN;
}
static int frame_matches(const int frame[4],const int plane[4]) {
    for(int i=0;i<4;i++) {
        if(frame[i]<0 || frame[i]>4096 || frame[i]<plane[i]-8 || frame[i]>plane[i]+8)return 0;
    }
    return 1;
}
static int parse_layer(char *line,const int box[4],struct layer_observation *obs) {
    extern char *strstr(const char *,const char *);
    extern int sscanf(const char *,const char *,...);
    if(!strstr(line,"BUF") || !strstr(line,"enable") || strstr(line,"disable"))return FIT_UNKNOWN;
    const char *fmt=strstr(line,"fmt["),*crop=strstr(line,"crop["),*frame=strstr(line,"frame[");
    const char *fb=strstr(line,"fb[");
    int format,x,y,w,h,f[4],bw=0,bh=0;
    if(!fmt || !crop || !frame || sscanf(fmt+4,"%5d",&format)!=1 || format<64 || format>95 ||
       sscanf(crop+5,"%5d ,%5d ,%5d ,%5d ]",&x,&y,&w,&h)!=4 ||
       sscanf(frame+6,"%5d ,%5d ,%5d ,%5d ]",&f[0],&f[1],&f[2],&f[3])!=4 ||
       x<0 || y<0 || w<1 || h<1 || x+w>4096 || y+h>4096)return FIT_UNKNOWN;
    if(fb)sscanf(fb+3,"%5d ,%5d",&bw,&bh);
    const int physical[]={480-box[1]-box[3],box[0],box[3],box[2]};
    int rotated=frame_matches(f,physical),match=rotated || frame_matches(f,box);
    /* Keep one numeric diagnostic if the driver rounded the destination
       beyond the tolerance. Never infer orientation from another layer. */
    if(match || !obs->frame[2])*obs=(struct layer_observation){
        {w,h},{bw,bh},{f[0],f[1],f[2],f[3]},match};
    if(!match)return FIT_UNKNOWN;
    int shape=rotated?source_fit(h,w):source_fit(w,h);
    /* A scaler can report its output dimensions in both fields. Don't let
       the current selection become evidence of the phone's orientation. */
    if(w==f[2] && h==f[3])return FIT_UNKNOWN;
    return shape;
}
static int read_layers(char *data,const int box[4],struct layer_observation *obs) {
    extern char *strchr(const char *,int);
    int result=FIT_UNKNOWN;
    while(data && *data) {
        char *next=strchr(data,'\n');if(next)*next++=0;
        int shape=parse_layer(data,box,obs);
        if(shape && result && shape!=result)return FIT_UNKNOWN;
        if(shape)result=shape;
        data=next;
    }
    return result;
}
#endif
