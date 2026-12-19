#include <assert.h>
#include "../profile.h"
#include "menu_layout.h"
int main(void) {
    assert(!mirror_profile_for(0,0));
    assert(!mirror_profile_for(6115,0));
    assert(!mirror_profile_for(6114,1));
    assert(!has_december_menu(3374328,0x130fba1a));
    assert(!has_december_menu(3374327,0x130fba1b));
    const struct mirror_profile *p=mirror_profile_for(0,has_december_menu(3374328,0x130fba1b));
    assert(p && p->restart_has_flag && p->restart==0x128f0c && p->status==0x11a838);
    assert(p->show==0x11a700 && p->mask==0xb2b28 && p->queue==0x11dc84);
    p=mirror_profile_for(6112,0);
    assert(p && !p->restart_has_flag && p->restart==0xf844c && p->queue==0x135644);
    p=mirror_profile_for(6114,0);
    assert(p && p->restart_has_flag && p->restart==0xbaa4c && p->mask==0xddb30);
}
