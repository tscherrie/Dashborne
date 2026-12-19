#ifndef DASHBORNE_AIRPLAY_H
#define DASHBORNE_AIRPLAY_H
/* UI thread only. The AirPlay tile and the full-screen viewer have one
   projection session. The owner must release it before its view is recycled. */
enum { DB_AIRPLAY_ERROR=-1, DB_AIRPLAY_OFF=0, DB_AIRPLAY_WAIT=1, DB_AIRPLAY_VIDEO=2 };
struct dashborne_airplay {
    unsigned int version,size;
    int (*begin)(const void *owner,const int xywh[4]);
    int (*tick)(const void *owner);
    int (*end)(const void *owner);
};
#endif
