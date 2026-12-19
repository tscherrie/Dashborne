#include <assert.h>
#include "../diagnostics.c"
int main(void) {
    struct status v={0};
    record(&v,"extensions: activated widget-example\n");assert(!v.count);
    record(&v,"startup\n");
    record(&v,"extensions: activated screen-mirroring\n");
    record(&v,"extension: widgets: native child views ready\n");
    record(&v,"extensions: activated tesla-model\n");
    assert(v.count==2 && v.widgets && !strcmp(v.mirror,"Ready"));
    record(&v,"extension: screen-mirroring: decoder ready and video plane shown\n");
    assert(!strcmp(v.mirror,"Video displayed"));
    record(&v,"startup\n");
    record(&v,"private contents\n");
    assert(!v.count && !v.widgets && !strcmp(v.mirror,"Inactive"));
    assert(matches("assets/diagnostics.ftu",742,0x14352e69ul));
    assert(!matches("assets/diagnostics.ftu",741,0x14352e69ul));
    assert(!matches("assets/diagnostics.ftu",742,0x14352e60ul));
    assert(!diagnostics_stop());
    pending=1;assert(diagnostics_stop()==-1);
    pending=0;live=&v;assert(diagnostics_stop()==-1);
}
