/* Stadium Zero resident code. */

#include "global.h"

void __osSpSetStatus(s32 arg0) {
    (*(volatile s32 *)0xA4040010) = arg0;
}
