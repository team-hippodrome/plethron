/* Stadium Zero resident code. */

#include "global.h"

void osDpSetStatus(u32 arg0) {
    (*(volatile s32 *)0xA410000C) = arg0;
}
