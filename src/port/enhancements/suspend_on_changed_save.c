// The suspended tournament that a changed Game Boy save leaves behind (port of stadion PR 316). Compiled with the game
// code.
//
// When another program changes a linked Game Boy save while the game runs, the game stops at the Transfer Pak error
// screen (src/port/transfer_pak.cpp, Port_GbSaveDisturbed), and the tournament being played would be lost. Before that
// screen, the game's own continue data is written, as by ちゅうだんする at トーナメントをつづけますか？
// (Tournament_SaveContinueData): the main menu offers the tournament again after a restart, from the start of the
// battle (the record has no place for a battle's turns).
//
// Only the tournaments (the Lv. 50-55 tournament and the L1-30 cups) can be suspended, as in the game. Zero has no
// continues: a lost battle ends the tournament, so nothing is suspended after a loss.
//
// A team entered from the Game Boy cartridge's row on the entry screen (even when rentals fill it) is not suspended
// either; registered teams and the レンタルポケモン row are. The game resumes a cartridge team's tournament only
// while the cartridge's save is the one it was entered from (Tournament_LoadContinueData compares a snapshot that holds the
// save's checksum), as on the console after playing the Game Boy game in between, so the record could never be
// resumed; a tournament suspended earlier is left as it is instead.
#include <stdio.h>

#include "global.h"
#include "game_state.h"
#include "suspend_on_changed_save.h"
#include "text_lookup.h"
#include "pokemon_stats.h"

s32 Save_LoadSram(void);
void Tournament_SaveContinueData(void);
extern GbSavePortSnapshot gSessionGbSnapshot;

// The battle the tournament would be resumed at (gSessionContext.roundOrDemoId), or 0: no tournament, or one that is
// over.
static s32 sRound;

static s32 Suspend_Possible(void) {
    return (gSessionContext.mode == 1) || (gSessionContext.mode == 2); // the Lv. 50-55 tournament, the L1-30 cups
}

void Port_SuspendBattleStarts(void) {
    sRound = Suspend_Possible() ? gSessionContext.roundOrDemoId : 0;
}

void Port_SuspendBattleEnds(void) {
    if (sRound == 0) {
        return;
    }
    // won: the next battle, as ちゅうだんする saves it (after the final the tournament is over); lost: over
    sRound = ((gSessionContext.battleSides[0].unk_1C == 1) && (gSessionContext.roundOrDemoId < 8))
                 ? gSessionContext.roundOrDemoId + 1
                 : 0;
}

void Port_SuspendRunEnds(void) {
    sRound = 0;
}

void Port_SuspendForChangedSave(s32 port) {
    s8 round = gSessionContext.roundOrDemoId;

    if (!Port_GbSaveDisturbed(port) || (sRound == 0)) {
        return;
    }
    if (gSessionGbSnapshot.gameType != 0) {
        fprintf(stderr, "[gbpak] the tournament is not suspended: its team is from the Game Boy cartridge, which has "
                        "changed, so the game would not resume it\n");
        sRound = 0;
        return;
    }
    if (!Save_LoadSram()) {
        fprintf(stderr, "[gbpak] the tournament could not be suspended: no memory for the N64 save\n");
        return;
    }
    // Tournament_SaveContinueData saves the battle after roundOrDemoId, as its ちゅうだんする comes before the round
    // moves on.
    gSessionContext.roundOrDemoId = sRound - 1;
    Tournament_SaveContinueData();
    gSessionContext.roundOrDemoId = round;
    fprintf(stderr, "[gbpak] tournament suspended: mode %d, cup %d, battle %d\n", (int)gSessionContext.mode,
            (int)gSessionContext.modeSelection, (int)sRound);
    sRound = 0;
}

const char* Port_GbSaveChangedText(void) {
    static const char en[] = "The Game Boy save has been\nmodified by an external process\nand Plethron cannot continue.\n"
                             "Please restart Plethron.";
    const char* t = Port_Text_LookupId("PORT_GB_SAVE_CHANGED");

    if ((t != NULL) && (*t != '\0')) {
        return t;
    }
    return (Port_Text_GetLanguage() == PORT_LANG_ORIGINAL) ? Port_Text_KanaOr("PORT_GB_SAVE_CHANGED", en) : en;
}
