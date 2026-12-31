// Trade-back moves legal (hippodrome-utils docs/specs/TRADEBACK_MOVES_LEGAL.md; off by default): Zero's moveset check
// (Battle_CheckMovesetLegality, run as each Pokémon comes out) knows only the Gen I games, so a move obtained through
// the Time Capsule from Gold, Silver or Crystal (learnt there at a lower level, a Gen II TM, a Crystal tutor move, a
// Gen II egg move, or a level-up move an egg hatched with because both parents knew it) is flagged illegal and tints
// the trainer's name in battle. With this on, a flagged move is cleared when hu_la_move_legal_level says the species
// can know it at its level: the rule level adjustment uses. It only clears flags, so what the game already accepts
// (its own event exceptions included) stays legal. Compiled with the game code.
#include <stdio.h>
#include <stdlib.h>

#include "global.h"
#include "fragments/battle/battle.h"

#include "enhancements.h"
#include "battle_enhancements.h"

#include <hippodrome/level_adjustment.h>

void PortEnh_TradebackLegality(ActivePokemon* pokemon) {
    BattleMonRuntime* rt = &pokemon->state.runtime;
    static s32 sLog = -1;
    s32 i;

    if (!Port_Enh_TradebackMovesLegalEnabled()) {
        return;
    }
    if (sLog < 0) {
        const char* v = getenv("PORT_ENH_LOG");
        sLog = (v != NULL && *v != '\0' && *v != '0');
    }
    for (i = 0; i < 4; i++) {
        s32 need;
        if (pokemon->state.moveSlotIllegality[i] != 1 || rt->moves[i] == 0) {
            continue;
        }
        need = hu_la_move_legal_level(rt->species, rt->moves[i]);
        if (need == 0 || (need > 0 && rt->level >= need)) {
            pokemon->state.moveSlotIllegality[i] = 0;
            if (sLog) {
                fprintf(stderr, "[tradeback-legal] species %d L%d move %d: legal from Lv. %d\n", rt->species, rt->level,
                        rt->moves[i], need);
            }
        }
    }
}
