/* Stadium Zero resident code (next to libultra io/piacs.c). */

#include "global.h"

extern OSDevMgr __osPiDevMgr;
extern u32 __osPiAccessQueueEnabled;
extern OSThread D_80102CB0;
extern OSMesgQueue D_80103E60;
extern OSMesg D_80103E78[1];
extern OSMesgQueue __osPiAccessQueue;
void func_80054C2C(void);
void __osPiCreateAccessQueue(void);
s32 osPiRawStartDma(s32, u32, void*, u32);
s32 osEPiRawStartDma(OSPiHandle*, s32, u32, void*, u32);
void __osDevMgrMain(void*);
void func_80054AB0(OSPri pri, OSMesgQueue* cmdQ, OSMesg* cmd_buf, s32 cmd_msg_cnt) {
    u32 saved_mask;
    OSPri old_pri;
    OSPri my_pri;

    if (__osPiDevMgr.active) {
        return;
    }
    func_80054C2C();
    osCreateMesgQueue(cmdQ, cmd_buf, cmd_msg_cnt);
    osCreateMesgQueue(&D_80103E60, D_80103E78, 1);

    if (!__osPiAccessQueueEnabled) {
        __osPiCreateAccessQueue();
    }

    osSetEventMesg(OS_EVENT_PI, &D_80103E60, (OSMesg)0x22222222);
    old_pri = -1;
    my_pri = osGetThreadPri(NULL);

    if (my_pri < pri) {
        old_pri = my_pri;
        osSetThreadPri(NULL, pri);
    }

    saved_mask = __osDisableInt();
    __osPiDevMgr.active = 1;
    __osPiDevMgr.thread = &D_80102CB0;
    __osPiDevMgr.cmdQueue = cmdQ;
    __osPiDevMgr.evtQueue = &D_80103E60;
    __osPiDevMgr.acsQueue = &__osPiAccessQueue;
    __osPiDevMgr.dma = osPiRawStartDma;
    __osPiDevMgr.edma = osEPiRawStartDma;
    osCreateThread(&D_80102CB0, 0, __osDevMgrMain, &__osPiDevMgr, &D_80103E60, pri);
    osStartThread(&D_80102CB0);
    __osRestoreInt(saved_mask);

    if (old_pri != -1) {
        osSetThreadPri(NULL, old_pri);
    }
}

extern OSPiHandle D_80102BC0;
extern OSPiHandle D_80102C38;

/**
 * Fills in the two PI device handles used by the PI manager: D_80102BC0 for domain 1
 * and D_80102C38 for domain 2. Each handle's latency, pulse width, page size and
 * release duration are read back from the matching PI_BSD_DOMx_*_REG registers (the
 * current bus timings), and its domain field is set to PI_DOMAIN1 / PI_DOMAIN2.
 * Called from func_80054AB0 (the PI manager start-up).
 */
void func_80054C2C(void) {
    D_80102BC0.latency = IO_READ(PI_BSD_DOM1_LAT_REG);
    D_80102BC0.pulse = IO_READ(PI_BSD_DOM1_PWD_REG);
    D_80102BC0.pageSize = IO_READ(PI_BSD_DOM1_PGS_REG);
    D_80102BC0.relDuration = IO_READ(PI_BSD_DOM1_RLS_REG);
    D_80102BC0.domain = PI_DOMAIN1;
    D_80102C38.latency = IO_READ(PI_BSD_DOM2_LAT_REG);
    D_80102C38.pulse = IO_READ(PI_BSD_DOM2_PWD_REG);
    D_80102C38.pageSize = IO_READ(PI_BSD_DOM2_PGS_REG);
    D_80102C38.relDuration = IO_READ(PI_BSD_DOM2_RLS_REG);
    D_80102C38.domain = PI_DOMAIN2;
}
