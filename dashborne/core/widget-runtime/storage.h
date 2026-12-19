#ifndef DBW_STORAGE_H
#define DBW_STORAGE_H
/* Match the length used by the stock layout import/export UI. */
#define WIDGET_LAYOUT_RAM "/tmp/db-widgets1.json"
_Static_assert(sizeof(WIDGET_LAYOUT_RAM)==sizeof("/data/pagelayout.json"),"layout path length");
int layout_prepare(int december);
int layout_save(int december);
void layout_cleanup(void);
#endif
