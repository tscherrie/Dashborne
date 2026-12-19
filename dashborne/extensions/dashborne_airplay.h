#ifndef DASHBORNE_AIRPLAY_H
#define DASHBORNE_AIRPLAY_H
/* UI thread only. The AirPlay tile and the full-screen viewer have one
   projection session. The owner must release it before its view is recycled. */
enum { DB_AIRPLAY_ERROR=-1, DB_AIRPLAY_OFF=0, DB_AIRPLAY_WAIT=1, DB_AIRPLAY_VIDEO=2,
       DB_AIRPLAY_DISCONNECTED=3 };
struct dashborne_airplay {
    unsigned int version,size;
    int (*begin)(const void *owner,const int xywh[4]);
    int (*tick)(const void *owner);
    int (*end)(const void *owner);
    /* Optional v1 tail. Resize only the current owner's live video plane.
       Returns zero on success. Keep the previous bounds on a failed resize. */
    int (*resize)(const void *owner,const int xywh[4]);
};
#endif
