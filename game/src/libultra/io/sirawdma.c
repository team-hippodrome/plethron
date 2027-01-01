/* Stadium Zero resident code. */

#include "global.h"
#include "m2c_macros.h"

s32 __osSiRawStartDma(s32 arg0, s32 arg1) {
    if ((*(volatile s32 *)0xA4800018) & 3) {
        return -1;
    }
    if (arg0 == 1) {
        osWritebackDCache(arg1, 0x40);
    }
    (*(volatile s32 *)0xA4800000) = osVirtualToPhysical(arg1);
    if (arg0 == 0) {
        (*(volatile s32 *)0xA4800004) = 0x1FC007C0;
    } else {
        (*(volatile s32 *)0xA4800010) = 0x1FC007C0;
    }
    if (arg0 == 0) {
        osInvalDCache(arg1, 0x40);
    }
    return 0;
}
