#ifndef DASHBORNE_DEVICE_H
#define DASHBORNE_DEVICE_H
struct device_row { const char *label; char value[192]; };
void device_bind(void *stock, void *runtime);
void device_log_compatibility(void (*logger)(const char *));
/* Only describes the Extra menu ABI. Other modules validate independently. */
int device_extra_layout(void);
int device_incompatible_bundle(const char *id);
void device_refresh(void);
unsigned int device_count(void);
const struct device_row *device_row(unsigned int index);
#endif
