/* Stadium Zero resident code. */

#include "global.h"

u32 osAiGetStatus(void) {
    return (*(volatile s32 *)0xA450000C);
}
