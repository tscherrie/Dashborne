#include "stock_compat.h"
#include "dashborne_extension.h"
#include "receiver.h"
#include "profile.h"
#include "window.h"
#include "tile_session.h"
typedef __SIZE_TYPE__ usize;
typedef __UINTPTR_TYPE__ uintptr;
extern int open(const char *, int, ...), close(int), read(int, void *, unsigned int);
extern unsigned long crc32(unsigned long, const unsigned char *, unsigned int);
extern int mprotect(void *, usize, int);
extern long syscall(long, ...);
extern void *fopen(const char *, const char *);
extern char *fgets(char *, int, void *);
extern int fclose(void *), sscanf(const char *, const char *, ...);
struct image_info { const char *name; void *base; const char *symbol; void *address; };
extern int dladdr(const void *, struct image_info *);
static const struct dashborne_host *host;
struct memory_page {void *address; int protection;};
static struct memory_page mask_page,network_page;
static int (*started)(void);
static void *restart;
static void (*restart_legacy)(void),(*restart_current)(int);
static struct receiver_patches patches;
static struct mirror_session session;
static struct tile_session tile;
static int tile_start(const void *owner,const int *box) {
    int rc=tile_begin(&tile,&session,owner,box,window_busy());
    if(!rc)host->log(host,"screen-mirroring: AirPlay tile requested");
    return rc;
}
static int tile_poll(const void *owner) {return tile_tick(&tile,&session,owner);}
static int tile_stop(const void *owner) {return tile_release(&tile,&session,owner);}
static int tile_reposition(const void *owner,const int *box) {
    return tile_resize(&tile,&session,owner,box);
}
static void fullscreen(void) {
    if(tile.owner && tile_stop(tile.owner)) {
        host->log(host,"screen-mirroring: tile still restoring projection");return;
    }
    window_open();
}
DASHBORNE_EXTENSION_EXPORT const struct dashborne_airplay *dashborne_airplay_v1(void) {
    static const struct dashborne_airplay api={1,sizeof(api),tile_start,tile_poll,tile_stop,tile_reposition};
    return host && session.ops?&api:0;
}
static void *controller;
static void *(*controller_instance)(void);
static int (*projection_enable)(void),(*link_type)(void),(*manual_off)(void *);
static void (*inhibit)(void *,unsigned int,int),(*request_restart)(unsigned short,unsigned short,int);
static void (*video_hide)(void),(*video_play)(void);
static int (*video_show)(unsigned int,int,int,int,int);
static struct video_status (*video_status)(void);
static int mode(int protocol) {return receiver_mode(&patches,protocol);}
static void (*network_change)(int);
static int (*network_mode)(void);
static int off(void) {return manual_off(controller);}
static void hold(int value) {inhibit(controller,0x80,value);}
static void mirror_restart(void) {request_restart(1888,384,1);}
static void stock_restart(void) {
    if(restart_current)restart_current(0);else restart_legacy();
}
static int show(unsigned int generation,int aspect) {
    struct mirror_rect r=tile.owner?tile.physical:aspect_physical_rect(aspect);
    return video_show(generation,r.left,r.top,r.width,r.height);
}
static const struct session_ops operations={
    .mode=mode,.manual_off=off,.restart_mirror=mirror_restart,.restart_stock=stock_restart,
    .hold=hold,.show=show
};
static void log_message(const char *s) { if (host) host->log(host,s); }
static int fingerprint(const char *path, unsigned int size, unsigned int expected) {
    int fd=open(path,0); if(fd<0)return 0;
    unsigned char buffer[4096]; unsigned int count=0; unsigned long crc=0; int n;
    while((n=read(fd,buffer,sizeof(buffer)))>0) {
        if((unsigned int)n>size-count) {close(fd);return 0;}
        count+=(unsigned int)n; crc=crc32(crc,buffer,(unsigned int)n);
    }
    close(fd);return n==0 && count==size && crc==expected;
}
static int map_page(uintptr address,struct memory_page *page) {
    void *file=fopen("/proc/self/maps","r"); if(!file)return 0;
    char line[512],perms[8]; unsigned long start,end;
    uintptr aligned=address&~(uintptr)4095;
    int valid=0;
    while(fgets(line,sizeof(line),file)) {
        if(sscanf(line,"%lx-%lx %4s",&start,&end,perms)!=3 || aligned<start || aligned+4096>end)continue;
        /* Only a readable, executable private mapping of this verified image. */
        if(perms[0]=='r' && perms[2]=='x' && perms[3]=='p') {
            page->address=(void *)aligned; page->protection=5|(perms[1]=='w'?2:0); valid=1;
        }
        break;
    }
    fclose(file);return valid;
}
static int protect_mask(int writable) {
    return mprotect(mask_page.address,4096,mask_page.protection|(writable?2:0));
}
static int protect_network(int writable) {
    return mprotect(network_page.address,4096,network_page.protection|(writable?2:0));
}
static int flush(void *begin,void *end) {
    /* ARM Linux cacheflush: synchronize the modified instruction on all cores. */
    return (int)syscall(0xf0002L,(uintptr)begin,(uintptr)end,0L);
}
static int activate(const struct dashborne_host *api) {
    if(!api || api->abi_version!=DASHBORNE_EXTENSION_ABI || api->struct_size<sizeof(*api) || !api->resolve || !api->log || host)return -1;
    host=api;
    int version=db_stock_version();
    const struct mirror_profile *profile=mirror_profile_for(version,db_december_menu());
    if(!profile ||
       !fingerprint("/lib/libeasyui.so",826052u,0xece0feecu) ||
       !fingerprint("/res/lib/liblylinkui.so",50480u,0x30f47c7du) ||
       !fingerprint("/res/bin/lylinkapp_ab",149332u,0x75af0e16u) ||
       !fingerprint("/res/lib/libairplay.so",1415532u,0x0bf80d9eu)) {
        log_message("screen-mirroring: unsupported app/projection fingerprint");return -1;
    }
    *(void **)(&started)=host->resolve(host->official_library,"_ZN2lk17is_lylink_startedEv");
    restart=host->resolve(host->official_library,profile->restart_has_flag?"_ZN7lkvideo13restartLylinkEb":"_ZN7lkvideo13restartLylinkEv");
    struct image_info image;
    if(!started || !restart || !dladdr((void *)restart,&image) || !image.base ||
       (uintptr)restart!=(uintptr)image.base+profile->restart ||
       (uintptr)started!=(uintptr)image.base+profile->started) {
        log_message("screen-mirroring: link API mismatch");return -1;
    }
    if(profile->restart_has_flag)*(void **)(&restart_current)=restart;
    else *(void **)(&restart_legacy)=restart;
    if(!api->register_activity || !api->owns_callback)return -1;
#define BIND(var,sym,offset) do { \
    *(void **)(&(var))=host->resolve(host->official_library,sym); \
    if((uintptr)(var)!=(uintptr)image.base+(offset)){log_message("screen-mirroring: missing or changed " #var);return -1;} \
}while(0)
    BIND(controller_instance,"_ZN17DisplayController8instanceEv",profile->controller);
    BIND(inhibit,"_ZN17DisplayController17inhibitDisplayOffENS_11InhibitUserEb",profile->inhibit);
    BIND(manual_off,"_ZN17DisplayController17getUserDisplayOffEv",profile->manual_off);
    BIND(projection_enable,"_ZN2lk17enable_projectionEv",profile->enable);
    BIND(link_type,"_ZN2lk15get_lylink_typeEv",profile->type);
    BIND(request_restart,"_ZN2lk15request_restartEttb",profile->request);
    BIND(video_hide,"_ZN2lk10video_hideEv",profile->hide);
    BIND(video_play,"_ZN2lk11video_startEv",profile->play);
    BIND(video_show,"_ZN2lk10video_showEjiiii",profile->show);
    BIND(video_status,"_ZN2lk16get_video_statusEv",profile->status);
#undef BIND
    controller=controller_instance();
    if(!controller || (((unsigned char *)controller)[8]&0x80)) {
        log_message("screen-mirroring: display controller unavailable or in use");return -1;
    }
    uintptr address=(uintptr)image.base+profile->mask;
    if(!map_page(address,&mask_page) || *(unsigned int *)address!=0xe3a01012u) {
        log_message("screen-mirroring: receiver configuration mismatch");return -1;
    }
    patches.mask=(struct instruction_patch){(unsigned int *)address,0xe3a01012u,0xe3001400u,0,protect_mask,flush};
    /* Miracast is optional: an unavailable receiver must not disable AirPlay. */
    *(void **)(&network_change)=host->resolve(host->official_library,"_ZN3net11change_modeE10net_mode_e");
    *(void **)(&network_mode)=host->resolve(host->official_library,"_ZN3net8get_modeEv");
    uintptr gate=(uintptr)image.base+profile->queue;
    int miracast=(uintptr)network_change==(uintptr)image.base+profile->change_mode &&
        (uintptr)network_mode==(uintptr)image.base+profile->get_mode &&
        fingerprint("/res/lib/libwfd.so",124288u,0xd0db4e86u) &&
        fingerprint("/res/bin/p2p_supplicant",883552u,0x70c7d50cu) &&
        map_page(gate,&network_page) && *(unsigned int *)gate==0x13530001u;
    if(miracast) {
        /* Permit Wi-Fi Direct in the restart queue; station mode still blocks it. */
        patches.network_gate=(struct instruction_patch){(unsigned int *)gate,
            0x13530001u,0x13530000u,0,protect_network,flush};
    } else log_message("screen-mirroring: Miracast unavailable; AirPlay remains available");
    static struct session_ops bound;
    bound=operations;bound.enable=projection_enable;bound.type=link_type;
    bound.hide=video_hide;bound.video=video_status;bound.play=video_play;
    bound.network=network_change;bound.network_mode=network_mode;
    session=(struct mirror_session){.ops=&bound,.protocol=MIRROR_AIRPLAY,
        .supported=MIRROR_SUPPORT(MIRROR_AIRPLAY)|(miracast?MIRROR_SUPPORT(MIRROR_MIRACAST):0)};
    if(window_bind(host,&session)) {
        log_message("screen-mirroring: cannot register the viewer");return -1;
    }
    if(!host->register_extra ||
       host->register_extra(host,"viewer","Screen Mirroring",
           "AirPlay or experimental Miracast. Back restores CarPlay / Android Auto.",fullscreen))return -1;
    log_message(miracast?"screen-mirroring: AirPlay and experimental Miracast available":
                         "screen-mirroring: AirPlay available");
    log_message("screen-mirroring: Extra entry ready; stock CarPlay/Android Auto unchanged");
    return 0;
}
static int deactivate(void) {
    if(tile.owner && tile_stop(tile.owner))return -1;
    if(window_cleanup()) {
        log_message("screen-mirroring: viewer or callback cleanup pending; restart required");return -1;
    }
    if(receiver_mode(&patches,MIRROR_STOCK))return -1;
    session=(struct mirror_session){0};controller=0;
    host=0;started=0;restart=0;restart_legacy=0;restart_current=0;patches=(struct receiver_patches){0};
    return 0;
}
DASHBORNE_EXTENSION_EXPORT const struct dashborne_extension *dashborne_extension_v1(void) {
    static const struct dashborne_extension extension={DASHBORNE_EXTENSION_ABI,sizeof(struct dashborne_extension),"screen-mirroring",activate,deactivate};
    return &extension;
}
