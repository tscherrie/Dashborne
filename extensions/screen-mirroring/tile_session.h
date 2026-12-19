#ifndef MIRROR_TILE_SESSION_H
#define MIRROR_TILE_SESSION_H
#include "dashborne_airplay.h"
#include "session.h"
struct tile_session {
    const void *owner;
    struct mirror_rect physical;
    int previous_aspect,previous_protocol,played;
};
static int tile_bounds(const int *box,struct mirror_rect *out) {
    if(!box||box[2]<2||box[3]<2||box[2]>1920||box[3]>480||
       box[0]<0||box[1]<0||box[0]>1920-box[2]||box[1]>480-box[3]||
       ((box[0]|box[1]|box[2]|box[3])&1))return 0;
    *out=(struct mirror_rect){480-box[1]-box[3],box[0],box[3],box[2]};return 1;
}
static int tile_release(struct tile_session *t,struct mirror_session *s,const void *owner) {
    if(!t->owner)return 0;
    if(t->owner!=owner || session_close(s))return -1;
    s->aspect=t->previous_aspect;s->protocol=t->previous_protocol;
    *t=(struct tile_session){0};return 0;
}
static int tile_begin(struct tile_session *t,struct mirror_session *s,const void *owner,
                      const int *box,int viewer_busy) {
    if(!owner || t->owner || viewer_busy || !s->ops || (s->state!=MIRROR_CLOSED && s->state!=MIRROR_ERROR) ||
       s->changed || s->network_owned || !tile_bounds(box,&t->physical))return -1;
    t->owner=owner;t->previous_aspect=s->aspect;t->previous_protocol=s->protocol;
    s->protocol=MIRROR_AIRPLAY;s->aspect=PHONE_PORTRAIT;
    if(session_open(s)){tile_release(t,s,owner);return -1;}
    return 0;
}
static int tile_tick(struct tile_session *t,struct mirror_session *s,const void *owner) {
    if(!owner || t->owner!=owner)return DB_AIRPLAY_OFF;
    session_tick(s);
    if(s->state==MIRROR_PLAYING){t->played=1;return DB_AIRPLAY_VIDEO;}
    /* session_tick clears play_requested when the sender link goes away.
       A decoder changing resolution with the same link is still waiting. */
    if(s->state==MIRROR_WAITING && t->played && !s->play_requested)return DB_AIRPLAY_DISCONNECTED;
    if(s->state==MIRROR_WAITING)return DB_AIRPLAY_WAIT;
    return DB_AIRPLAY_ERROR;
}
static int tile_resize(struct tile_session *t,struct mirror_session *s,const void *owner,
                       const int *box) {
    struct mirror_rect next;
    if(!owner || t->owner!=owner || s->state!=MIRROR_PLAYING || !s->displayed ||
       !tile_bounds(box,&next) || s->ops->manual_off())return -1;
    struct mirror_rect old=t->physical;
    t->physical=next;
    if(s->ops->show(s->displayed,s->displayed_aspect))return 0;
    t->physical=old;
    return -1;
}
#endif
