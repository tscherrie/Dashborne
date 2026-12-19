#ifndef EXTRA_WINDOW_H
#define EXTRA_WINDOW_H
#include "dashborne_extension.h"
/* Only use after checking the host ABI. Reasons are fixed labels, never device data. */
static inline int extra_reject(const struct dashborne_host *h,const char *reason) {
    if(h->log)h->log(h,reason);
    return -1;
}
int extra_window_bind(const struct dashborne_host *);
void extra_window_open(void);
int extra_window_cleanup(void);
#endif
