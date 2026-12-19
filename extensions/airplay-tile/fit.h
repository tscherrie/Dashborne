#ifndef AIRPLAY_TILE_FIT_H
#define AIRPLAY_TILE_FIT_H
/* Fit the complete source into an even, in-bounds plane. The receiver reports
   transport size, not iPhone orientation. The placement fixes the aspect. */
static int fit_tile(int width,const int area[4],int r[4]) {
    if(area[2]<8 || area[3]<8 || area[2]>1920 || area[3]>480 ||
       area[0]<0 || area[1]<0 || area[0]>1920-area[2] || area[1]>480-area[3])return 0;
    int a,b;
    switch(width) {
        case 250:a=1290;b=2796;break;
        case 510:a=16;b=9;break;
        case 770:case 1030:case 1290:case 1550:a=2796;b=1290;break;
        default:return 0;
    }
    int x=(area[0]+1)&~1,y=(area[1]+1)&~1;
    int w=((area[0]+area[2])&~1)-x,h=((area[1]+area[3])&~1)-y;
    int rw=w,rh=h;
    if(w*b>h*a)rw=((h*a+b)/(2*b))*2;
    else rh=((w*b+a)/(2*a))*2;
    if(rw<2 || rw>w || rh<2 || rh>h)return 0;
    r[0]=x+(((w-rw+2)/4)*2);r[1]=y+(((h-rh+2)/4)*2);r[2]=rw;r[3]=rh;
    return 1;
}
#endif
