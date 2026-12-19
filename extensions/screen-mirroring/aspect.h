#ifndef MIRROR_ASPECT_H
#define MIRROR_ASPECT_H
enum { PHONE_PORTRAIT, PHONE_LANDSCAPE, VIDEO_WIDE, VIDEO_CLASSIC,
       VIDEO_VERTICAL, SCREEN_STRETCH, MIRROR_ASPECT_COUNT };
/* LayoutPosition is four consecutive signed 32-bit fields in the guarded runtime. */
struct mirror_rect { int left,top,width,height; };
_Static_assert(sizeof(struct mirror_rect)==16,"Native LayoutPosition ABI");
static inline int aspect_index(int value) {
    return value>=0 && value<MIRROR_ASPECT_COUNT?value:0;
}
static inline const char *aspect_label(int value) {
    static const char *const labels[]={"iPhone portrait","iPhone landscape","16:9 video",
                                      "4:3 video","9:16 video","Stretch to fill"};
    return labels[aspect_index(value)];
}
static inline struct mirror_rect aspect_rect(int value) {
    /* A fixed 1888x384 AirPlay transport can carry either orientation.
       Fit 1290x2796 or 2796x1290 in the panel, rounded to even pixels.
       The final entry deliberately restores the old stretched view. */
    static const int widths[]={222,1040,854,640,270,1920};
    int width=widths[aspect_index(value)];
    return (struct mirror_rect){(1920-width)/2,0,width,480};
}
static inline struct mirror_rect aspect_physical_rect(int value) {
    struct mirror_rect r=aspect_rect(value);
    return (struct mirror_rect){480-r.top-r.height,r.left,r.height,r.width};
}
#endif
