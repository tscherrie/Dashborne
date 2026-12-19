#ifndef MIRROR_PROFILE_H
#define MIRROR_PROFILE_H
/* Keep the complete projection ABI together. No profile is the default.
   December uses the bool overload and the same 12-byte video status. */
struct mirror_profile {
    unsigned int restart,started,controller,inhibit,manual_off;
    unsigned int enable,type,request,hide,play,show,status;
    unsigned int mask,change_mode,get_mode,queue;
    int restart_has_flag;
};
static inline const struct mirror_profile *mirror_profile_for(int version,int december) {
    static const struct mirror_profile v6112={
        0xf844c,0x132ffc,0x115898,0x11585c,0x11584c,
        0x132f00,0x132a90,0x1331ac,0x132830,0x133084,0x1328e8,0x132a20,
        0xd10f8,0xa1b28,0xa1df8,0x135644,0
    };
    static const struct mirror_profile v6114={
        0xbaa4c,0x133ccc,0xff544,0xff508,0xff4f8,
        0x133bcc,0x133738,0x133e7c,0x1334d8,0x133d54,0x133590,0x1336c8,
        0xddb30,0xaa570,0xaa840,0x13630c,1
    };
    static const struct mirror_profile dec10={
        0x128f0c,0x11aebc,0xdec4c,0xdec10,0xdec00,
        0x11ad04,0x11a880,0x11b06c,0x11a634,0x11af44,0x11a700,0x11a838,
        0xb2b28,0xb1d54,0xb2024,0x11dc84,1
    };
    if(december)return version?0:&dec10;
    if(version==6114)return &v6114;
    if(version==6112)return &v6112;
    return 0;
}
#endif
