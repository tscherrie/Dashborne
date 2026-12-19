#ifndef DASHBORNE_MENU_LAYOUT_H
#define DASHBORNE_MENU_LAYOUT_H
/* The 2026-12-10 dashboard is verified for the Extra menu callback ABI only.
   Do not treat it as a 6.11.x build for plugins with other dependencies. */
static inline int has_december_menu(unsigned int size,unsigned long crc) {
    return size==3374328u && crc==0x130fba1bul;
}
#endif
