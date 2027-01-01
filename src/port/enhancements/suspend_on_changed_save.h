#pragma once
#include "global.h"

// Changed Game Boy save (suspend_on_changed_save.c, port of stadion PR 316). Port_GbSaveDisturbed (transfer_pak.cpp):
// another program changed the save of the Game Boy game on controller `port` (0-3) since the game started; its
// cartridge reports errors until the next start. The tournament battle that is suspended when that stops the game:
// BattleStarts, State_Battle before each tournament battle; BattleEnds, the tournament's result scene; RunEnds, the
// tournament is left or over; ForChangedSave, Game_ShutdownAndLoadFragment before the Transfer Pak error screen for
// `port` (does nothing for a real one).
s32 Port_GbSaveDisturbed(s32 port);
void Port_SuspendBattleStarts(void);
void Port_SuspendBattleEnds(void);
void Port_SuspendRunEnds(void);
void Port_SuspendForChangedSave(s32 port);
// The Transfer Pak error screen's message in that case (PORT_GB_SAVE_CHANGED), UTF-8.
const char* Port_GbSaveChangedText(void);
