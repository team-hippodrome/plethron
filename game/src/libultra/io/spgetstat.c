/* Stadium Zero resident code. */

#include "global.h"

s32 __osSpGetStatus(void) {
    return (*(volatile s32 *)0xA4040010);
}
