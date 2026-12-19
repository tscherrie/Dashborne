#include <assert.h>
#include <string.h>
#define open(...) fake_open(__VA_ARGS__)
#define read fake_read
#define close fake_close
#define crc32 fake_crc
#include "../data.c"
#undef open
#undef read
#undef close
#undef crc32
static int linked=1;
static unsigned char b[64];
static int connected(const void *p){(void)p;return linked;}
static int velocity=42,gear;
static int get_speed(void){return velocity;}
static int get_gear(void){return gear;}
static void *get_blinkers(void){return b;}
static unsigned int bytes=3374328,app_crc=0x130fba1b,ui_crc=0xece0feec,remaining;
static int ui,missing_gear;
static unsigned int addr[6]={0,12};
static unsigned char demo_mode;
static unsigned short status;
static char legend[4]={'P','R','N','D'};
int fake_open(const char *p,int f,...) {
    assert(!f);ui=!strcmp(p,"/lib/libeasyui.so");
    assert(ui||!strcmp(p,"/res/lib/libzkgui.so"));remaining=ui?826052:bytes;return 1;
}
int fake_read(int fd,void *p,unsigned int size) {
    assert(fd==1);if(size>remaining)size=remaining;
    remaining-=size;memset(p,0,size);return (int)size;
}
int fake_close(int fd){assert(fd==1);return 0;}
unsigned long fake_crc(unsigned long c,const unsigned char *p,unsigned int n) {
    (void)c;(void)p;(void)n;return ui?ui_crc:app_crc;
}
static void *resolve(void *h,const char *symbol) {
    (void)h;
    if(strstr(symbol,"commander_paired_addr"))return addr;
    if(strstr(symbol,"isConnectedTo"))return (void *)connected;
    if(strstr(symbol,"status_flags_"))return &status;
    if(strstr(symbol,"DEMO_MODE_ACTIVE"))return &demo_mode;
    if(strstr(symbol,"getSpeed"))return (void *)get_speed;
    if(strstr(symbol,"getGearIndex"))return missing_gear?0:(void *)get_gear;
    if(strstr(symbol,"5gearsE"))return legend;
    assert(0 && "The December adapter cannot read legacy vehicle data");return 0;
}
static void logger(const struct dashborne_host *h,const char *msg){(void)h;assert(msg);}
static int bind_fake(void) {
    const struct dashborne_host api={.resolve=resolve,.log=logger};
    db_stock_cached_version=db_stock_december_menu=0;
    return tm_data_bind(&api);
}
static void test_december(void) {
    struct tm_reading r;
    bytes--;assert(bind_fake()==-1);bytes++;
    app_crc++;assert(bind_fake()==-1);app_crc--;
    ui_crc++;assert(bind_fake()==-1);ui_crc--;
    missing_gear=1;assert(bind_fake()==-1);missing_gear=0;
    legend[0]='?';assert(bind_fake()==-1);legend[0]='P';
    assert(!bind_fake()&&tm_data_december()&&!medium&&!slow&&!blinkers);
    for(gear=0;gear<4;gear++) {
        tm_data_read(&r);assert(r.connected&&r.gear==gear+1&&r.speed==42);
        assert(!r.open&&!r.known&&!r.lights_known&&!r.low_beam&&!r.high_beam);
        assert(!r.left&&!r.right&&!r.detected_left&&!r.detected_right);
    }
    tm_data_read(&r);assert(!r.connected && !r.gear);
    gear=-1;tm_data_read(&r);assert(!r.connected);gear=3;
    velocity=-1;tm_data_read(&r);assert(!r.connected);
    velocity=401;tm_data_read(&r);assert(!r.connected);velocity=0;
    tm_data_read(&r);assert(r.connected&&r.gear==TM_DRIVE&&r.speed==0);
    status=0x30;tm_data_read(&r);assert(!r.connected);status=0;
    demo_mode=1;tm_data_read(&r);assert(!r.connected);demo_mode=0;
    linked=0;tm_data_read(&r);assert(!r.connected);linked=1;
    addr[1]=0;tm_data_read(&r);assert(!r.connected);
}
int main(void) {
    unsigned int m[64]={0},s[64]={0},pair[8]={0};
    unsigned char d=0;unsigned short f=0;
    medium=(void *)m;slow=(void *)s;paired=(void *)pair;demo=&d;flags=&f;
    connected_to=connected;speed=get_speed;blinkers=get_blinkers;
    pair[1]=12;m[0]=TM_DRIVE;b[0x25]=b[0x35]='N';
    struct tm_reading r;tm_data_read(&r);assert(r.connected&&r.gear==TM_DRIVE&&r.speed==42);
    unsigned char *raw=(void *)s;const int offsets[]={0xd1,0xd3,0xd0,0xd2,0xd4,0xd5};
    for(unsigned int mask=0;mask<64;++mask) {
        for(int p=0;p<6;++p)raw[offsets[p]]=(mask>>p)&1;
        tm_data_read(&r);assert(r.known==63&&r.open==mask);
    }
    raw[0xd1]=255;tm_data_read(&r);assert(r.known==62&&r.open==62);
    b[0x25]='G';b[0x38]=1;tm_data_read(&r);assert(r.left&&!r.right);
    /* Side detection must never turn on a vehicle lamp. Both outputs can
       coexist with turn signals, including a red collision-warning phase. */
    b[0x25]='O';b[0x35]='O';m[0x34/4]=1;m[0x38/4]=2;
    tm_data_read(&r);assert(!r.left&&!r.right&&r.detected_left&&r.detected_right);
    b[0x25]='R';b[0x35]='G';tm_data_read(&r);
    assert(r.left&&r.right&&r.detected_left&&r.detected_right);
    b[0x38]=0;tm_data_read(&r);assert(!r.left&&!r.right&&r.detected_left&&r.detected_right);
    m[0x34/4]=3;m[0x38/4]=255;tm_data_read(&r);assert(!r.detected_left&&!r.detected_right);
    unsigned char *lamp=(void *)m;
    for(int l=0;l<2;++l)for(int h=0;h<2;++h) {
        lamp[0x5e]=l;lamp[0x5f]=h;tm_data_read(&r);
        assert(r.lights_known&&r.low_beam==l&&r.high_beam==h);
    }
    lamp[0x5e]=255;tm_data_read(&r);assert(!r.lights_known&&!r.low_beam);
    f=0x10;tm_data_read(&r);assert(!r.connected&&!r.known);
    f=0;d=1;tm_data_read(&r);assert(!r.connected&&!r.known);
    d=0;linked=0;tm_data_read(&r);assert(!r.connected);
    linked=1;pair[1]=0;tm_data_read(&r);assert(!r.connected);
    test_december();
}
