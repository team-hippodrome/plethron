/* Stadium Zero fragment000_80C00. */
/* C ported from the Stadium 1 decomp: src/fragments/gb_tower_emulator/gb_tower_emulator_7F9A0.c. */

#include "global.h"
#include "audio_and_gb_emulator.h"
#include "variables.h"
typedef struct unk_func_812009D0 {
  /* 0x00 */ u8 unk00[0x34];
  /* 0x34 */ u8 data[0x10];  
  /* 0x44 */ u16 unk_44;
  /* 0x46 */ u8 unk_46;
  /* 0x47 */ u8 unk47;
  /* 0x48 */ u8 unk_48;
  /* 0x49 */ u8 unk_49;
  /* 0x4A */ u8 unk_4A;
} unk_func_812009D0;
extern OSThread gGbPakServiceThread;
extern u8 gGbPakServiceThreadStack[0x1000];
extern OSMesg gGbPakServiceQueueMessages[4];
extern OSMesgQueue gGbPakServiceQueue;
extern OSMesgQueue* gGbPakSiEventQueue;
extern volatile u8 gGbPakServiceThreadActive;
extern u8 gGbEmuPresentationMode;
extern unk_D_8122C4FA gGbEmuButtonBindingSelections;
extern u8* gGbEmuFont1Data;
extern u8* gGbEmuFont2Data;
void func_812070A0(void);
void GbApu_SelectRegionClock(s32);
void GbApu_QueueRegisterWrite(u16, u8, u16);
void GbApu_ResetChannels(void);
void GbApu_Reset(u8*); // PORT: matches the definition
void GbAudio_FrameStub(void);
void GbAudio_SetMenuSoundMode(s32);
#define GB_EMU_PAL_Y_SCALE 0.833f

#include "m2c_macros.h"

s32 GbEmu_PixelOpDitherA(s32 arg0, s32 arg1);
s32 GbEmu_PixelOpDitherB(s32 arg0, s32 arg1);
s32 GbEmu_PixelOpAverage555(s32 arg0, s32 arg1);
s32 GbEmu_PixelOpReplace(UNUSED s32 arg0, s32 arg1);
void GbEmu_BlitWithPixelOp(u16* dst, u16* src, s32 mode, s32 width, s32 height);
void GbEmu_BlitTinted(u16* dst, u16* src, s32 color, s32 width, s32 height);
void GbEmu_BlendColorWithAlphaMap(u16* dst, u8* alpha_map, s32 color, s32 width, s32 height, u32 alpha_stride);
void GbEmu_Delay(OSTime arg0);
void GbEmu_BlendScrollingLayer(u16* arg0, u16* arg1, s16* arg2, s32 arg3, s32 arg4);

extern M2C_UNK D_81156480;
/**
 * Writes `value` to cartridge address `address` (an MBC1 register) through the Transfer Pak: puts
 * the value in the last byte of the 0x20-byte block D_81156480 and writes the block with
 * osGbpakReadWrite. Returns the osGbpakReadWrite result.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPak_InitializeCartridgeMapper, whose MBC1 writes the 2026-11-12
 * Transfer Pak trace showed.
 */
s32 GbPak_WriteMapperRegister(void *arg0, s32 address, s32 value) {
    M2C_FIELD(&D_81156480, s8 *, 0x1F) = value;
    return osGbpakReadWrite(((GbPakChannel*)(arg0))->pfs, 1, address, &D_81156480, 0x20);
}

/**
 * Puts the MBC1 into a known state: RAM enable (0x0A), RAM banking mode,
 * bank 0, ROM banking mode, ROM bank 1. Caches pakRomBank/pakRamBank/pakMbcMode.
 * Seen in play (2026-11-12): the Transfer Pak trace shows the MBC1 writes 0x0000=0x0A, 0x6000=1,
 * 0x4000=0, 0x6000=0, 0x4000=0 and 0x2100=1 in that order.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPak_IoThreadMain.
 */
s32 GbPak_InitializeCartridgeMapper(unk_D_8122B2C0* arg0) {
  s32 ret;

  if (!(ret = GbPak_WriteMapperRegister(arg0, 0, 0xA))    && !(ret = GbPak_WriteMapperRegister(arg0, 0x6000, 1))
   && !(ret = GbPak_WriteMapperRegister(arg0, 0x4000, 0)) && !(ret = GbPak_WriteMapperRegister(arg0, 0x6000, 0))
   && !(ret = GbPak_WriteMapperRegister(arg0, 0x4000, 0)) && !(ret = GbPak_WriteMapperRegister(arg0, 0x2100, 1))) {
      // PORT: the fields at 0x9D-0x9F of the N64 layout (raw byte offsets land inside the host's pointers)
      ((GbPakChannel*)arg0)->unk9D[0] = 1;
      ((GbPakChannel*)arg0)->unk9D[1] = 0;
      ((GbPakChannel*)arg0)->unk9D[2] = 0;
  }
  
  return ret;
}

/*
 * GbPak_VerifyProbeBlock
 *
 * Operates on a record arg0 that looks like the one GbPak_TransferBankedRam
 * takes (it holds a handle at 0x50 and is passed to func_81102344 in both),
 * but that is inferred from those uses only. Sets the byte at 0xA2 to 2 and
 * saves then clears the byte at 0x98. Calls func_81102344(arg0, word94 >> 13) (the same
 * bank-select helper GbPak_TransferBankedRam uses with address / 0x2000);
 * if that returns 0, calls osGbpakReadWrite with the handle at 0x50, the
 * mode 0 (GbPak_WriteMapperRegister passes 1 here), the address (word94 & 0x1FFF) | 0xA000,
 * the buffer D_811564A0 and a length of 0x20; if that also returns 0, calls
 * bcmp(D_811564A0, entry, 0x20) where entry is the 0x20-byte record
 * number byte9C of the table at D_811564C0. If the last result is 0 the byte
 * at 0xA2 is reset to 0. The saved byte at 0x98 is restored and the first
 * non-zero (or final) result is returned.
 *
 * What osGbpakReadWrite mode 0 and bcmp do, and what the two tables
 * hold, is not established. Matching notes: the unused first local `pad`
 * places `sp28` at sp+0x28, and the table index is scaled as
 * `(x << 1) << 4` because a single `<< 5` (or `* 0x20`) uses one temporary
 * register fewer and does not match.
 */
s32 func_81102344(unk_D_8122B2C0* arg0, s32 arg1); // PORT: matches GbPak_SelectRamBank
extern M2C_UNK D_811564A0;
extern M2C_UNK D_811564C0;
/**
 * Reads the 0x20-byte cartridge RAM probe block back at sramAddr and compares it with the copy for
 * this channel in D_811564C0. Returns 0 when it matches.
 * Seen in play (2026-11-14) ran in the 「レポートできませんでした」 ("Couldn't save") recovery flow (state forced to 20, cartridge
 * removal faked by stubbing GbPak_IsCartridgeInserted); called from GbPak_IoThreadMain.
 */
s32 GbPak_VerifyProbeBlock(void *ch) {
    s32 pad; // FAKE: stack padding
    s32 sp28;
    s32 var_v0;
    s32 var_v1;

    ((GbPakChannel*)(ch))->unkA2 = 2;
    sp28 = (s32) ((GbPakChannel*)(ch))->unk98;
    ((GbPakChannel*)(ch))->unk98 = 0U;
    var_v0 = func_81102344(ch, (u32) ((GbPakChannel*)(ch))->sramAddr >> 0xD);
    var_v1 = var_v0;
    if (var_v0 == 0) {
        var_v0 = osGbpakReadWrite(((GbPakChannel*)(ch))->pfs, 0, ((((GbPakChannel*)(ch))->sramAddr & 0x1FFF) | 0xA000) & 0xFFFF, &D_811564A0, 0x20);
        var_v1 = var_v0;
        if (var_v0 == 0) {
            var_v0 = bcmp(&D_811564A0, (u8 *)&D_811564C0 + ((((GbPakChannel*)(ch))->channel << 1) << 4), 0x20);
            var_v1 = var_v0;
        }
    }
    if (var_v0 == 0) {
        ((GbPakChannel*)(ch))->unkA2 = 0;
    }
    ((GbPakChannel*)(ch))->unk98 = (u8) sp28;
    return var_v1;
}


/**
 * Reads the Transfer Pak status into status (0x9B) and fails with 0x63 unless bits 0 and 3 are
 * both set, i.e. the pak is powered and a cartridge is inserted. Seen in play (2026-11-12): runs
 * before every transfer while Pocket Monsters Green loads.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPak_IoThreadMain.
 */
s32 GbPak_CheckCartInserted(s8 *arg0) {
    s32 temp_v0;
    s32 var_v1;

    ((GbPakChannel*)(arg0))->unkA2 = 1;
    temp_v0 = osGbpakCheckConnector(((GbPakChannel*)(arg0))->pfs, &((GbPakChannel*)(arg0))->status) /* PORT: dropped an ignored third argument */;
    var_v1 = temp_v0;
    if ((temp_v0 == 0) && ((((GbPakChannel*)(arg0))->status & 9) != 9)) {
        var_v1 = 0x63;
    }
    if (var_v1 != 0) {
        return var_v1;
    }
    ((GbPakChannel*)(arg0))->unkA2 = 0;
    return 0;
}

s32 GbPak_InitializeCartridgeMapper(unk_D_8122B2C0* arg0); // PORT: matches GbPak_InitializeCartridgeMapper
s32 GbPak_WriteVerifiedSramBlock(s32, s32, s32);                     /* extern */

/**
 * Before each transfer: checks the connector, resets the mapper, re-reads the
 * cartridge header ID and compares it with cartridgeId (detects a swapped cartridge),
 * then re-verifies the RAM probe block if one was written.
 * Seen in play (2026-11-12): runs before each ROM read while Green streams in.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPak_ReadRomSummed.
 */
s32 GbPak_ProbeCartridge(u8 *arg0) {
    s32 ret;

    if (((!arg0) && (!arg0)) && (!arg0)) {  // FAKE
    }
    ret = 0;
    if (!(((GbPakChannel*)(arg0))->status & 1)) {
        ret = GbPak_CheckCartInserted(arg0);
        if (ret == 0) {
            ret = GbPak_InitializeCartridgeMapper(arg0);
            if ((ret == 0) && (((GbPakChannel*)(arg0))->status & 1) && (((GbPakChannel*)(arg0))->unk98 != 0)) {
                ret = GbPak_VerifyProbeBlock(arg0);
                if (ret == 0) {
                    ret = GbPak_WriteVerifiedSramBlock(((GbPakChannel*)(arg0))->channel, ((GbPakChannel*)(arg0))->sramAddr, ((GbPakChannel*)(arg0))->unk98);
                }
            }
        }
        if (ret != 0) {
            ((GbPakChannel*)(arg0))->status &= ~1;
        }
    }
    return ret;
}

/**
 * Selects the MBC1 ROM bank for a 0x4000-0x7FFF read of a linear ROM address,
 * switching to ROM banking mode and writing the upper bank bits when needed.
 * Seen in play (2026-11-12): its writes reached the emulated MBC1 as 0x6000=0, 0x4000=bank/32 and
 * 0x2100=bank (Transfer Pak trace).
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPak_ReadRomSummed.
 */
s32 GbPak_SelectRomAddress(unk_D_8122B2C0* arg0, s32 arg1) {
    s32 temp_a2;
    s32 var_v1;

    var_v1 = 0;
    ((GbPakChannel*)(arg0))->unk9D[1] = 0xFF;
    if (((GbPakChannel*)(arg0))->unk9D[2] != 0) {
        ((GbPakChannel*)(arg0))->unk9D[0] = 0xFF;
        var_v1 = GbPak_WriteMapperRegister(arg0, 0x6000, 0);
        if (var_v1 == 0) {
            ((GbPakChannel*)(arg0))->unk9D[2] = 0;
        }
    }
    if (var_v1 == 0) {
        if (arg1 != ((GbPakChannel*)(arg0))->unk9D[0]) {
            temp_a2 = arg1 / 32;
            if (temp_a2 != ((s32)((GbPakChannel*)(arg0))->unk9D[0] / 32)) {
                var_v1 = GbPak_WriteMapperRegister(arg0, 0x4000, temp_a2);
            }
            if (var_v1 == 0) {
                var_v1 = GbPak_WriteMapperRegister(arg0, 0x2100, arg1);
                if (var_v1 == 0) {
                    ((GbPakChannel*)(arg0))->unk9D[0] = arg1;
                }
            }
        }
    }
    return var_v1;
}

/**
 * Selects an 8 KB cartridge RAM bank (MBC1 RAM banking mode).
 * Seen in play (2026-11-12): wrote 0x6000=1 and 0x4000=bank on the emulated MBC1 before the SRAM
 * probe.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPak_WriteVerifiedSramBlock.
 */
s32 GbPak_SelectRamBank(unk_D_8122B2C0* arg0, s32 arg1) {
    s32 var_v1;

    var_v1 = 0;
    ((GbPakChannel*)(arg0))->unk9D[0] = 0xFF;
    if (((GbPakChannel*)(arg0))->unk9D[2] != 1) {
        ((GbPakChannel*)(arg0))->unk9D[1] = 0xFF;
        var_v1 = GbPak_WriteMapperRegister(arg0, 0x6000, 1);
        if (var_v1 == 0) {
            ((GbPakChannel*)(arg0))->unk9D[2] = 1;
        }
    }
    if ((var_v1 == 0) && (arg1 != ((GbPakChannel*)(arg0))->unk9D[1])) {
        var_v1 = GbPak_WriteMapperRegister(arg0, 0x4000, arg1);
        if (var_v1 == 0) {
            ((GbPakChannel*)(arg0))->unk9D[1] = arg1;
        }
    }
    return var_v1;
}

extern GbPakChannel D_811561C8[4];
/**
 * Reads the Transfer Pak status; returns 0 only when bit 7 is set and bit 6 is clear.
 * Seen in play (2026-11-12): polled every fourth frame (request 8) while Green runs; the emulated
 * status 0x89 passes.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPak_IoThreadMain.
 */
s32 GbPak_CheckTransferStatus(OSPfs* arg0) {
    s32 ret = osGbpakGetStatus(arg0, &D_811561C8[arg0->channel].status);

    if (ret == 0) {
        ret = (D_811561C8[arg0->channel].status & 0xC0) ^ 0x80;
    }
    return ret;
}

s32 GbPak_ProbeCartridge(u8*);
s32 GbPak_SelectRomAddress(unk_D_8122B2C0* arg0, s32 arg1); // PORT: matches GbPak_SelectRomAddress
s32 GbPak_CheckTransferStatus(OSPfs*);
/**
 * Reads size bytes of cartridge ROM at addr into buf through the Transfer Pak, selecting the MBC
 * bank for the 0x4000-0x7FFF window, and adds every byte read to sum. The bank checksum check in
 * GbPak_IoThreadMain (request 6) compares these sums with the known-cartridge tables. Seen in
 * play: two 0x2000-byte reads per bank while Green loads.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPak_IoThreadMain.
 */
s32 GbPak_ReadRomSummed(u8* arg0) {
    s32 ret;
    u8* buf;
    s32 addr;
    s32 remaining;
    s32 size;
    s32 sum;
    s32 off;

    ret = GbPak_ProbeCartridge(arg0);
    buf = ((GbPakChannel*)(arg0))->buf;
    addr = ((GbPakChannel*)(arg0))->addr;
    remaining = ((GbPakChannel*)(arg0))->size;
    if ((ret == 0) && (addr < 0x4000)) {
        if ((addr + remaining) >= 0x4001) {
            size = 0x4000 - addr;
        } else {
            size = remaining;
        }
        ret = osGbpakReadWrite(((GbPakChannel*)(arg0))->pfs, 0, addr, buf, size);
        if (ret == 0) {
            sum = 0;
            for (ret = size; ret != 0; ret--) {
                sum += *buf++;
            }
            ((GbPakChannel*)(arg0))->sum += sum;
            remaining -= size;
            addr = 0x4000;
        }
    }
    while ((ret == 0) && (remaining != 0)) {
        ret = GbPak_SelectRomAddress(arg0, addr / 0x4000);
        if (ret == 0) {
            off = addr & 0x3FFF;
            if ((off + remaining) >= 0x4001) {
                size = 0x4000 - off;
            } else {
                size = remaining;
            }
            ret = osGbpakReadWrite(((GbPakChannel*)(arg0))->pfs, 0, (off | 0x4000) & 0xFFFF, buf, size);
            if (ret == 0) {
                sum = 0;
                for (ret = size; ret != 0; ret--) {
                    sum += *buf++;
                }
                ((GbPakChannel*)(arg0))->sum += sum;
                remaining -= size;
                addr = (addr + 0x4000) & ~0x3FFF;
            }
        }
    }
    if (ret == 0) {
        ret = GbPak_CheckTransferStatus(((GbPakChannel*)(arg0))->pfs);
    }
    return ret;
}

s32 GbPak_ProbeCartridge(u8*);
s32 func_81102344(unk_D_8122B2C0* arg0, s32 arg1); // PORT: matches GbPak_SelectRamBank
s32 GbPak_CheckTransferStatus(OSPfs*);

/**
 * Reads (is_write == 0) or writes (is_write != 0) transferSize bytes of banked cartridge
 * RAM at gbAddress, selecting each 8 KB bank as it goes.
 * Seen in play (2026-11-12): starting GB from the main menu ran this as a read (is_write 0) of
 * cartridge RAM, just before GbPak_CheckGen1SaveChecksum checked the save; returned 0.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbPak_IoThreadMain.
 */
s32 GbPak_TransferBankedRam(u8* arg0, s32 arg1) {
    s32 temp_v0;
    s32 var_s0;
    s32 var_s1;
    u8* var_s3;
    s32 var_v0;
    s32 var_v1;
    s32 var_s2;

    var_v0 = GbPak_ProbeCartridge(arg0);
    var_v1 = var_v0;
    var_s3 = ((GbPakChannel*)(arg0))->buf;
    var_s2 = ((GbPakChannel*)(arg0))->addr;
    var_s1 = ((GbPakChannel*)(arg0))->size;
    while ((var_v0 == 0) && (var_s1 != 0)) {
        var_v0 = func_81102344(arg0, var_s2 / 0x2000);
        var_v1 = var_v0;
        if (var_v0 == 0) {
            temp_v0 = var_s2 & 0x1FFF;
            if ((temp_v0 + var_s1) >= 0x2001) {
                var_s0 = 0x2000 - temp_v0;
            } else {
                var_s0 = var_s1;
            }
            var_v0 = osGbpakReadWrite(((GbPakChannel*)(arg0))->pfs, arg1, (temp_v0 | 0xA000) & 0xFFFF, var_s3, var_s0);
            var_v1 = var_v0;
            var_s3 += var_s0;
            var_s1 -= var_s0;
            var_s2 = (var_s2 + 0x2000) & ~0x1FFF;
        }
    }
    if (var_v0 == 0) {
        var_v1 = GbPak_CheckTransferStatus(((GbPakChannel*)(arg0))->pfs);
    }
    return var_v1;
}

/* One 6-byte entry of the bank list; the list ends with a 0xFF bank byte. */
typedef struct GbpakBankEntry {
    /* 0x0 */ u8 bank; // bit 7 set: SRAM bank, clear: ROM bank
    /* 0x1 */ u8 unk1[5];
} GbpakBankEntry; // size = 0x6
extern volatile u8 D_81156476;
extern OSMesgQueue D_81156458;
/**
 * Called once a frame while the cartridge streams in. Queues the next ROM bank (request 6) or
 * SRAM bank (request 7) from the channel's bank list that is not loaded yet. Once all are loaded
 * it checks the running byte sum against the header's global checksum (error 2 on mismatch),
 * powers the pak off (request 4) and sets D_81156476 to 2. Seen in play: streamed all 32 banks of
 * Green, after which bankState was all zero.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbEmu_UpdateFrame.
 */
void GbPak_QueueNextBankLoad(GbPakChannel* ch) {
    GbpakBankEntry* entry;

    if ((D_81156476 != 0) && (ch->request == 0)) {
        if (ch->error) {
            return;
        }
        entry = (GbpakBankEntry*)ch->bankList;
        if (D_81156476 == 2) {
            D_81156476 = 0;
            return;
        }
        for (; entry->bank != 0xFF; entry++) {
            if (entry->bank & 0x80) {
                volatile u8* state = &ch->sramState[entry->bank & 0x7F];
                if (*state) {
                    *state = 2;
                    ch->addr = (entry->bank & 0x7F) << 13;
                    ch->buf = ch->sramBuf + ch->addr;
                    ch->size = 0x2000;
                    ch->request = 7;
                    ch->unkA1 = 1;
                    goto found;
                }
            } else {
                volatile u8* state = &ch->bankState[entry->bank & 0x7F];
                if (*state) {
                    *state = 2;
                    ch->request = 6;
                    ch->addr = (entry->bank & 0x7F) << 14;
                    ch->buf = ch->romBuf + ch->addr;
                    ch->size = 0x2000;
                    ch->unkA1 = 1;
                    goto found;
                }
            }
        }

        // PORT: the header's global checksum is big-endian (was a u16 read of the two bytes)
        if ((((ch->checksum[0] << 8) | ch->checksum[1]) ^ ((ch->sum - ch->checksum[0]) - ch->checksum[1])) & 0xFFFF) {
            ch->error = 2;
            return;
        }
        ch->request = 4;
        osSendMesg(&D_81156458, (OSMesg)(intptr_t)ch->channel, 1); // PORT: OSMesg value
        D_81156476 = 2;
        return;
    found:
        ch->bankEntry = (u8*)entry;
        osSendMesg(&D_81156458, (OSMesg)(intptr_t)ch->channel, 1); // PORT: OSMesg value
    }
}

extern volatile u8 D_81156475;
extern volatile u8 D_81156476;
extern OSMesgQueue D_81156458;

/**
 * Queues the ROM bank `bank` for loading (request 6, state 3) ahead of the bank list order and
 * waits for the I/O thread. Returns -2 when no load is running or the channel is busy, and -1
 * when the bank is not in the list or the transfer failed. Seen in play: GbEmu_LoadCartridge
 * requests bank 0 first.
 * Seen in play (2026-11-14) ran when the GB Player started (main menu GB, はい "Yes") with JP Green in the
 * Transfer Pak; called from GbEmu_LoadCartridge.
 */
s32 GbPak_RequestBankLoad(s32 chan, s32 bank) {
    u8* entry;
    u8* state;

    while (D_81156475 != 0) { Port_GbIoSpin(); // PORT: let the Transfer Pak thread take its time (transfer_pak.cpp PaceTransfer)
    }
    if ((D_81156476 == 0) || (D_811561C8[chan].request != 0) || (D_811561C8[chan].error != 0)) {
        return -2;
    }
    for (entry = D_811561C8[chan].bankList; *entry != 0xFF; entry += 6) {
        if (bank == *entry) {
            goto found;
        }
    }
    return -1;

found:
    state = &D_811561C8[chan].bankState[bank];
    if (*state != 0) {
        *state = 3;
        D_811561C8[chan].request = 6;
        D_811561C8[chan].addr = (*entry & 0x7F) << 14;
        D_811561C8[chan].buf = D_811561C8[chan].addr + D_811561C8[chan].romBuf;
        D_811561C8[chan].size = 0x2000;
        D_811561C8[chan].bankEntry = entry;
        if (!entry && !entry && !entry) {} // FAKE: empty test found by the permuter; only changes instruction scheduling
        osSendMesg(&D_81156458, (OSMesg)(intptr_t)D_811561C8[chan].channel, 1); // PORT: OSMesg value
        while (D_81156475 != 0) { Port_GbIoSpin(); // PORT: let the Transfer Pak thread take its time (transfer_pak.cpp PaceTransfer)
        }
    }
    if (D_811561C8[chan].error != 0) {
        return -1;
    }
    return 0;
}

extern volatile u8 D_81156475;
extern volatile u8 D_81156476;
extern volatile u8 D_81156477;
extern OSMesgQueue D_81156458;

/**
 * Once the ROM has loaded, finds the first 256-byte block of cartridge RAM whose blockState is 0
 * (changed by the game) and queues request 5 to write it back to the cartridge. Returns 1 while
 * the I/O thread is busy, 2 when a write was queued, 3 when it must wait, 4 on a pak error and 0
 * when nothing is dirty. Seen in play: runs every frame of GbEmu_UpdateFrame once Green is
 * running.
 * Seen in play (2026-11-14) ran while Green's intro played in the GB Player; called from
 * GbEmu_UpdateFrame.
 */
s32 GbPak_WriteBackDirtySramBlock(s32 arg0) {
    s32 chan = arg0;
    GbPakChannel* ch;
    GbPakChannel* ch2;
    u32 i;

    if (D_81156475 != 0) {
        return 1;
    }
    ch = &D_811561C8[chan];
    ch2 = ch;
    if (ch->error != 0) {
        return 4;
    }
    for (i = 0; i < ch2->ramSize >> 8; i++) {
        if (ch->blockState[i] == 0) {
            if (D_81156476 == 0 && D_81156477 != 0) {
                ch->blockState[i] = 1;
                ch->blockDirty[i] = 0;
                ch->request = 5;
                ch->addr = i << 8;
                ch->buf = ch->ramBuf + (i << 8);
                ch->size = 0x100;
                osSendMesg(&D_81156458, (OSMesg)(intptr_t)chan, 1); // PORT: OSMesg value
                return 2;
            }
            return 3;
        }
    }
    if (ch2->error == 0 && (ch2->status & 1)) {
        ch->request = 4;
        osSendMesg(&D_81156458, (OSMesg)(intptr_t)chan, 1); // PORT: OSMesg value
    }
    return 0;
}
