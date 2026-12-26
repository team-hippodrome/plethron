/* Stadium Zero fragment012_17ED00. */

#include "global.h"
#include "battle.h"
#include "battle_enhancements.h" // PORT: hippodrome-utils enhancements
#include "m2c_macros.h"
#include "StadionPort.h" // PORT: Port_DebugWeakCom

// PORT: the decomp called these without a prototype (IDO allows it; clang does not).
s32 BattleScene_ValidateSelectedPartyMember(ActivePokemon* arg0);

extern f32 D_82199EB0;
extern s32 D_82199EB8;

extern f32 D_FLT_82199EB0;

/**
 * Counts the command phase's frame timer (D_FLT_82199EB0) up to 150; returns 1
 * once it is there. Runs every frame while the sides pick their actions. The
 * COM's choice is timed off it: the COM runs at frame 1 (60 for a replacement
 * after a faint), the COM box shows its pick from frame 30, and the pick is
 * final at frame 90 (or 10 once the player has picked). Nothing times out.
 */
s32 BattleMenu_TickCommandTimer(void) {
    if (D_FLT_82199EB0 == 0.0f) {
        Port_SyncEvent("cmd"); // PORT: a command phase starts (tools/screen_diff sync:cmd; ares_ref hooks this entry)
    }
    if (D_FLT_82199EB0 >= 150.0f) {
        return 1;
    }
    D_FLT_82199EB0 += 1.0f;
    return 0;
}

extern f32 D_FLT_82199EB0;

/**
 * Resets the command phase's frame timer, once both actions are committed.
 */
void BattleMenu_ResetCommandTimer(void) {
    D_FLT_82199EB0 = 0.0f;
}

/**
 * While the Pokemon's command state (+0x79C) is 3, adds 0x38E to its action timer and
 * returns 1; otherwise returns 0.
 * @unverified Name guessed from the code.
 */
s32 BattleScene_ApplyForcedActionDelay(ActivePokemon* active_pokemon) {
    ActivePokemonState* temp_v1; // PORT: was s8*

    temp_v1 = &active_pokemon->state;
    if (active_pokemon->state.selectedCommandOption == 3) {
        M2C_FIELD(temp_v1, u16 *, 0x1E) = (u16) (M2C_FIELD(temp_v1, u16 *, 0x1E) + 0x38E);
        return 1;
    }
    return 0;
}

/**
 * Takes the trainer index at 0x7B8 as the commanding trainer (0x7B9) and uses that
 * trainer's controller port for this Pokémon.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleScene_SelectActiveController(ActivePokemon* arg0) {
    ActivePokemonState* ptr = &arg0->state;

    arg0->state.menuTeamMemberIndex = arg0->state.prevMenuTeamMemberIndex;
    ptr->controller = &gControllers[arg0->side->teamMember[arg0->state.menuTeamMemberIndex]->controllerPort];
}

s32 BattleScene_GetParticipantSideIndex(ActivePokemon* active_pokemon); // PORT: signature from the definition (fragments/battle/participants.c)
void BattleScene_SelectActiveController(ActivePokemon* arg0); // PORT: signature from the definition (fragments/battle/command_menu.c)
void BattleAnim_PlaySoundEffect3(void); // PORT: signature from the definition (fragments/battle/anim_sound.c)

/**
 * While the command menu option is 3, waits for L on the Pokemon's controller (unless the
 * other side's state byte is 16): then runs BattleScene_SelectActiveController for command 2, resets the option
 * and returns 0. Until then adds 0x38E to the action timer and returns 1.
 * @unverified Name guessed from the code.
 */
s32 BattleMenu_WaitForLAfterCommit(ActivePokemon* active_pokemon) {
    ActivePokemonState* state = &active_pokemon->state;
    ActivePokemonState* other = &sActivePokemon[BattleScene_GetParticipantSideIndex(active_pokemon) == 0]->state; // PORT: the argument was passed through a0
    Controller* controller = state->controller;
    s32 pad; // FAKE: stack padding

    if (state->selectedCommandOption == 3) {
        if ((controller->buttonPressed & 0x20) && (other->faintState != 0x10)) {
            if (state->selectedCommand == 2) {
                BattleScene_SelectActiveController(active_pokemon); // PORT: the extra arguments were ignored
            }
            state->selectedCommandOption = 0;
            BattleAnim_PlaySoundEffect3();
            return 0;
        }
        state->actionDelayTimer += 0x38E;
        return 1;
    }
    return 0;
}

/**
 * Stores the chosen move slot as the selected move and, unless selection is
 * locked, sets the move to use; handles slot 4 (no move chosen) separately.
 */
void BattleMenu_CommitMoveSelection(ActivePokemon* arg0) {
    BattleMonRuntime* temp_v1 = &arg0->state.runtime;
    ActivePokemonState* temp_v0 = &arg0->state;

    if (arg0->state.moveIndex != 4) {
        temp_v0->selectedMoveIndex = temp_v0->moveIndex;
        if (temp_v0->moveSelectionLocked == 0) {
            temp_v1->usedMove = temp_v1->moves[temp_v0->selectedMoveIndex];
        }
    } else {
        if (temp_v1->immobilizedReason & 0x20) {
            temp_v0->selectedMoveIndex = temp_v0->moveIndex;
        } else {
            temp_v0->moveIndex = 0;
            temp_v0->selectedMoveIndex = 0;
            temp_v1->usedMove = 0xA5;
        }
    }
}

extern s8* D_8218C6F0; // PORT: was s32, holds a pointer
/**
 * Fight menu check for a Pokemon with no usable PP: shows 「…は だすことの
 * できる わざが ない」 ("has no moves it can use"), then A confirms Struggle
 * (move slot 4) and L goes back. Returns 1 while this applies.
 */
s32 BattleMenu_HandleNoUsableMoves(arg0) ActivePokemon *arg0;
{
  s32 i;
  s32 temp_a1;
  s32 var_v1;
  ActivePokemonState *temp_v0;
  BattleMonRuntime *temp_a0;
  Controller *cont;
  temp_a0 = &arg0->state.runtime;
  cont = arg0->state.controller;
  var_v1 = 0;
  if (temp_a0->disabledMoveState != 0)
  {
    temp_a1 = temp_a0->disabledMoveState >> 4;
    for (i = 0; i < 4; i++)
    {
      if (temp_a1 != i)
      {
        var_v1 |= temp_a0->pp[i] & 0x3F;
      }
    }

  }
  else
  {
 do { for (i = 0; i < 4; i++) { var_v1 |= temp_a0->pp[i] & 0x3F; } } while (0); // FAKE
  }
  if (var_v1 == 0)
  {
    temp_v0 = &arg0->state;
    if ((*((s32 *) (((s8*)&arg0->captionState.active)))) == 0) // FAKE
    {
      if (temp_v0->selectedCommandOption == 0)
      {
        temp_v0->selectedCommandOption = 1;
      }
      ActivePokemon_ClearCaption(arg0);
      ActivePokemon_ShowCaption(arg0, D_8218C6F0, ActivePokemon_GetNickname(arg0));
    }
    else
      if (cont->buttonPressed & 0x20)
    {
      ActivePokemon_ClearCaption(arg0);
      arg0->state.selectedCommandOption = 0;
      BattleAnim_PlaySoundEffect3();
    }
    else
      if (cont->buttonPressed & 0x8000)
    {
      ActivePokemon_ClearCaption(arg0);
      temp_v0->actionDelayTimer = 0;
      temp_v0->selectedCommandOption = 3;
      temp_v0->moveIndex = 4;
    }
    return 1;
  }
  return 0;
}

extern s8* D_8218C6F4; // PORT: was s32, holds a pointer
extern s8* D_8218C6F8; // PORT: was s32, holds a pointer


/**
 * Checks the chosen move slot: shows a message and returns 1 if it has no PP or
 * is disabled, otherwise confirms it.
 * Seen in play (2026-11-12): with Poison Sting's PP set to 0, choosing it (C-Up) made this return
 * 1 and the game showed わざの のこりポイントが ない！ (No PP left for this move!) instead of starting the
 * turn.
 */
s32 BattleMenu_TryConfirmMove(ActivePokemon* arg0) {
    u8 flags;

    // PORT: was a view struct with the N64 offsets 0x7A0 (state.moveIndex) and 0x7F8 (state.runtime.pp)
    if (!(arg0->state.runtime.pp[arg0->state.moveIndex] & 0x3F)) {
        ActivePokemon_ClearCaption(arg0);
        ActivePokemon_ShowCaption(arg0, D_8218C6F4);
        return 1;
    }
    flags = arg0->state.runtime.disabledMoveState;
    if ((flags & 0xF) && ((flags >> 4) == arg0->state.moveIndex)) {
        ActivePokemon_ClearCaption(arg0);
        ActivePokemon_ShowCaption(arg0, D_8218C6F8);
        return 1;
    }
    arg0->state.actionDelayTimer = 0;
    arg0->state.selectedCommandOption = 3;
    arg0->state.showingCommandOptions = 0;
    return 0;
}

void BattleAnim_PlaySoundEffect2(void);
s32 BattleMenu_TryConfirmMove(ActivePokemon*);
/**
 * Maps the C buttons to the four move slots and tries to confirm the pressed one.
 */
void BattleMenu_HandleMoveButtons(ActivePokemon* arg0) {
    s32 buttons;
    Controller* ctrl; // PORT: was s8*

    ctrl = arg0->state.controller;
    buttons = M2C_FIELD(ctrl, u16*, 8);

    if ((buttons & 8) && (arg0->state.runtime.moves[0] != 0) && (arg0->state.runtime.moves[0] < 0xA6)) {
        BattleAnim_PlaySoundEffect2();
        arg0->state.moveIndex = 0;
        BattleMenu_TryConfirmMove(arg0);
    } else if ((buttons & 1) && (arg0->state.runtime.moves[1] != 0) && (arg0->state.runtime.moves[1] < 0xA6)) {
        BattleAnim_PlaySoundEffect2();
        arg0->state.moveIndex = 1;
        BattleMenu_TryConfirmMove(arg0);
    } else if ((buttons & 4) && (arg0->state.runtime.moves[2] != 0) && (arg0->state.runtime.moves[2] < 0xA6)) {
        BattleAnim_PlaySoundEffect2();
        arg0->state.moveIndex = 2;
        BattleMenu_TryConfirmMove(arg0);
    } else if ((buttons & 2) && (arg0->state.runtime.moves[3] != 0) && (arg0->state.runtime.moves[3] < 0xA6)) {
        BattleAnim_PlaySoundEffect2();
        arg0->state.moveIndex = 3;
        BattleMenu_TryConfirmMove(arg0);
    }
}

s32 BattleMenu_HandleNoUsableMoves(ActivePokemon* arg0);                              /* extern */
void BattleAnim_PlaySoundEffect1(void); // PORT: signature from the definition (fragments/battle/anim_sound.c)
void BattleAnim_PlaySoundEffect3(void); // PORT: signature from the definition (fragments/battle/anim_sound.c)

/**
 * Fight menu, every frame: L goes back to the command menu, holding R shows the
 * move list (sub[0x1C]), and the C buttons go to BattleMenu_HandleMoveButtons.
 * Callers reach the same address as BattleScene_HandlePlayerMoveSelection
 * (Stadium 1's name); merging the two names changes the prototype in
 * battle.h, so both stay for now.
 *
 * Does nothing unless the word at arg0 + 0x790 is 1 and BattleMenu_HandleNoUsableMoves()
 * returns 0. Then, with `rec` = the pointer at arg0 + 0x858 and `sub` =
 * &arg0->state:
 *  - if the word at arg0 + 0xA04 is non-zero: calls ActivePokemon_ClearCaption(arg0) when
 *    any of the bits 0xE03F is set in the halfword at rec + 8;
 *  - otherwise clears sub[0x20]; if sub[0x10] is 0 it sets it to 1 and
 *    returns; else if bit 0x20 of rec + 8 is set and bit 0x10 of the halfword
 *    at rec + 6 is clear, it clears sub[0x10], calls BattleAnim_PlaySoundEffect3(arg0) and
 *    returns; else it clears the byte sub[0x1C], and, when bit 0x10 of rec + 6
 *    is set, calls BattleAnim_PlaySoundEffect1(arg0) if bit 0x10 of rec + 8 is also set and
 *    sets the byte sub[0x1C] to 1; finally it calls BattleMenu_HandleMoveButtons(arg0).
 *
 * What the fields and the callees mean is not established (rec[6] and rec[8]
 * look like button/state bit masks but that is a guess from the masks only).
 * Matching notes: BattleAnim_PlaySoundEffect1 must be declared `void` (the result is unused;
 * an `M2C_UNK` return changes register allocation), and the unused `pad` local,
 * declared after `temp_v1`, moves the spill slot of `temp_v0` to sp+0x18.
 */
void BattleMenu_UpdateMoveMenu(ActivePokemon* arg0) {
    ActivePokemonState* temp_v0;
    Controller* temp_v1; // PORT: was void*
    UNUSED s32 pad; // FAKE: stack padding

    temp_v1 = arg0->state.controller;
    if (arg0->state.selectedCommand == 1) {
        PortEnh_ComboPickMenu(arg0, 0); // PORT: combo button (enhancement): the move menu is up
    }
    if ((arg0->state.selectedCommand == 1) && (BattleMenu_HandleNoUsableMoves(arg0) == 0 /* PORT: was implicit a0 */)) {
        temp_v0 = &arg0->state;
        if (arg0->captionState.active != 0) {
            if (M2C_FIELD(temp_v1, u16 *, 8) & 0xE03F) {
                ActivePokemon_ClearCaption(arg0);
            }
        } else {
            M2C_FIELD(temp_v0, s32 *, 0x20) = 0;
            if (M2C_FIELD(temp_v0, s32 *, 0x10) == 0) {
                M2C_FIELD(temp_v0, s32 *, 0x10) = 1;
                return;
            }
            if ((M2C_FIELD(temp_v1, u16 *, 8) & 0x20) && !(M2C_FIELD(temp_v1, u16 *, 6) & 0x10)) {
                M2C_FIELD(temp_v0, s32 *, 0x10) = 0;
                BattleAnim_PlaySoundEffect3();
                return;
            }
            M2C_FIELD(temp_v0, s8 *, 0x1C) = 0;
            if (M2C_FIELD(temp_v1, u16 *, 6) & 0x10) {
                if (M2C_FIELD(temp_v1, u16 *, 8) & 0x10) {
                    BattleAnim_PlaySoundEffect1();
                }
                M2C_FIELD(temp_v0, s8 *, 0x1C) = 1;
            }
            PortEnh_MoveMenuInput(arg0); // PORT: mid-battle move description (enhancement): the held D-pad direction
            BattleMenu_HandleMoveButtons(arg0);
        }
    }
}

/**
 * Marks the move menu as locked (+0x7B6) and updates it; returns 0.
 * Seen in play (2026-11-14) (Metronome bench, one movie per move, 1P Onix vs Pinsir on Splash, exec
 * breakpoint): ran only for Bide, Bind, Clamp, Fire Spin, Wrap.
 * @unverified Name guessed from the code.
 */
s32 BattleScene_HandlePlayerMoveSelectionLocked(ActivePokemon* active_pokemon, Controller* unused) // PORT: was s8* PORT: unused was M2C_UNK
{
  active_pokemon->state.moveSelectionLocked = 1; // FAKE
  if (1) // FAKE
  {
    active_pokemon->state.moveSelectionLocked = 1; // FAKE
    BattleMenu_UpdateMoveMenu(active_pokemon);
    active_pokemon->state.moveSelectionLocked = 1; // FAKE
  }
  return 0;
}

/**
 * Locks in a forced repeat of the Pokémon's current move (for example a multi-turn move)
 * after the usual delay.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (3 of the moves).
 * Seen in play (2026-11-14) (Metronome bench, one movie per move, 1P Onix vs Pinsir on Splash, exec
 * breakpoint): ran only for Dig, Fly, Hyper Beam, Petal Dance, Rage, Razor Wind, Skull Bash, Sky
 * Attack, Solar Beam, Thrash.
 * @unverified Name from Stadium 1.
 */
void BattleScene_ConfirmForcedMoveRepeat(ActivePokemon* arg0) {
    ActivePokemonState* ptr = &arg0->state;

    BattleScene_ApplyForcedActionDelay(arg0);
    ptr->moveSelectionLocked = 1;
    ptr->selectedCommandOption = 3;
    ptr->selectedMoveIndex = ptr->moveIndex;
}

/**
 * Commits a chosen switch: the picked party slot (state.actionChosen) becomes
 * state.rosterIndex. The switch counterpart of BattleMenu_CommitMoveSelection.
 */
void BattleMenu_CommitSwitchSelection(ActivePokemon* arg0) {
    arg0->state.rosterIndex = (s32) arg0->state.actionChosen;
    if (arg0->state.faintState != 0x10) {
        arg0->state.faintState = 0xFU;
    }
}

extern s8* D_8218C6FC; // PORT: was s32, holds a pointer

/**
 * Returns 1 if the chosen party member has HP left; otherwise plays the error sound,
 * shows a caption and returns 0.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
s32 BattleScene_ValidateSelectedPartyMember(ActivePokemon* arg0) {
    if (arg0->side->teamMember[arg0->state.menuTeamMemberIndex]->pokemonPicked[arg0->state.actionChosen].hp != 0) {
        return 1;
    }

    ActivePokemon_ClearCaption(arg0);
    ActivePokemon_ShowCaption(arg0, D_8218C6FC);
    return 0;
}

/**
 * Tag team: when either teammate's controller presses B, that teammate's
 * controller takes over this Pokemon's menu.
 * Seen in play (2026-11-13) in a Free Battle switch (1P switched to its second Pokémon) it ran when
 * B opened the Pokémon menu.
 * @unverified Name and comment guessed from the code.
 */
void BattleMenu_TakeControlOnBPress(ActivePokemon* arg0, Controller* arg1, Controller* arg2, s32 arg3) { // PORT: arg1, arg2 were u8*
    ActivePokemonState* state = &arg0->state;
    u16 mask;
    s32 m; // FAKE

    m = 0x4000;
    if (arg0->side->teamMember[0]->numberOfPokemonBrought == 3) {
        mask = m;
    } else {
        mask = 0x4000;
    }
    if (arg3 == 1) {
        if (arg1->buttonPressed & mask) {
            state->prevMenuTeamMemberIndex = state->menuTeamMemberIndex;
            state->menuTeamMemberIndex = 0;
            ActivePokemon_SetController(arg0, arg1);
        } else if (arg2->buttonPressed & mask) {
            state->prevMenuTeamMemberIndex = state->menuTeamMemberIndex;
            state->menuTeamMemberIndex = 0;
            ActivePokemon_SetController(arg0, arg2);
        }
    } else {
        if (arg1->buttonPressed & mask) {
            state->prevMenuTeamMemberIndex = state->menuTeamMemberIndex;
            state->menuTeamMemberIndex = 0;
            ActivePokemon_SetController(arg0, arg1);
        } else if (arg2->buttonPressed & mask) {
            state->prevMenuTeamMemberIndex = state->menuTeamMemberIndex;
            state->menuTeamMemberIndex = 1;
            ActivePokemon_SetController(arg0, arg2);
        }
    }
}

/**
 * Tag team: like BattleMenu_TakeControlOnBPress, but for the C buttons (the mask
 * depends on how many Pokemon were brought).
 * Seen in play (2026-11-13) (unattended Free Battle in which every Pokémon knows only Metronome, 40
 * turns): ran.
 * @unverified Name and comment guessed from the code.
 */
void BattleMenu_TakeControlOnCButtonPress(ActivePokemon* arg0, Controller* arg1, Controller* arg2, s32 arg3) { // PORT: arg1, arg2 were u8*
    ActivePokemonState* state = &arg0->state;
    u16 mask;

    if (arg0->side->teamMember[0]->numberOfPokemonBrought == 3) {
        mask = 0xD;
    } else {
        mask = 0xC00F;
    }
    if (arg3 == 1) {
        if (arg1->buttonPressed & mask) {
            state->prevMenuTeamMemberIndex = state->menuTeamMemberIndex;
            state->menuTeamMemberIndex = 0;
            ActivePokemon_SetController(arg0, arg1);
        } else if (arg2->buttonPressed & mask) {
            state->prevMenuTeamMemberIndex = state->menuTeamMemberIndex;
            state->menuTeamMemberIndex = 0;
            ActivePokemon_SetController(arg0, arg2);
        }
    } else {
        if (arg1->buttonPressed & mask) {
            state->prevMenuTeamMemberIndex = state->menuTeamMemberIndex;
            state->menuTeamMemberIndex = 0;
            ActivePokemon_SetController(arg0, arg1);
        } else if (arg2->buttonPressed & mask) {
            state->prevMenuTeamMemberIndex = state->menuTeamMemberIndex;
            state->menuTeamMemberIndex = 1;
            ActivePokemon_SetController(arg0, arg2);
        }
    }
}

extern s8* D_8218C700; // PORT: was s32, holds a pointer

/**
 * Clears the caption state and shows caption D_8218C700 with the Pokemon's nickname.
 * @unverified Name guessed from the code.
 */
void BattleMenu_ShowNicknameCaption(ActivePokemon* active_pokemon) { // PORT: was s32
    ActivePokemon_ClearCaption(active_pokemon); // PORT: the Pokémon was passed through a0
    ActivePokemon_ShowCaption(active_pokemon, D_8218C700, ActivePokemon_GetNickname(active_pokemon));
}

void BattleAnim_PlaySoundEffect2(void);

/**
 * Pokemon (switch) menu buttons: sets state.actionChosen to the party slot of
 * the pressed button and confirms the switch. With six Pokemon: C-Up 0,
 * C-Left 1, B 2, C-Right 3, C-Down 4, A 5 (the on-screen list uses the same
 * layout); with three: C-Up 0, C-Right 1, C-Down 2. Pressing the active
 * Pokemon's own button shows a message instead.
 */
void BattleMenu_HandleSwitchButtons(ActivePokemon* arg0, s8* arg1) {
    // PORT: was *(u8**)(menuTeamMemberIndex * 4 + arg0->side + 8), the N64 offset of teamMember[] (and the typed
    // pointer scaled it by sizeof(BattleSide))
    TeamRoster* team = arg0->side->teamMember[arg0->state.menuTeamMemberIndex];
    ActivePokemonState* state = &arg0->state;

    if (team->numberOfPokemonBrought == 3) {
        if (M2C_FIELD(arg1, u16*, 8) & 8) {
            arg0->state.actionChosen = 0;
        } else if (M2C_FIELD(arg1, u16*, 8) & 1) {
            arg0->state.actionChosen = 1;
        } else if (M2C_FIELD(arg1, u16*, 8) & 4) {
            arg0->state.actionChosen = 2;
        } else {
            return;
        }
    } else {
        if (M2C_FIELD(arg1, u16*, 8) & 8) {
            arg0->state.actionChosen = 0;
        }
        if (M2C_FIELD(arg1, u16*, 8) & 2) {
            arg0->state.actionChosen = 1;
        }
        if (M2C_FIELD(arg1, u16*, 8) & 0x4000) {
            arg0->state.actionChosen = 2;
        }
        if (M2C_FIELD(arg1, u16*, 8) & 1) {
            arg0->state.actionChosen = 3;
        }
        if (M2C_FIELD(arg1, u16*, 8) & 4) {
            arg0->state.actionChosen = 4;
        }
        if (M2C_FIELD(arg1, u16*, 8) & 0x8000) {
            arg0->state.actionChosen = 5;
        }
    }
    if (M2C_FIELD(arg1, u16*, 8) & 0xC00F) {
        if ((state->rosterIndex == state->actionChosen) && (state->teamMemberIndex == state->menuTeamMemberIndex)) {
            if (BattleScene_ValidateSelectedPartyMember(arg0) != 0) {
                BattleMenu_ShowNicknameCaption(arg0);
            }
        } else if (state->actionChosen <= (u32)(team->numberOfPokemonBrought - 1)) {
            if (BattleScene_ValidateSelectedPartyMember(arg0) != 0) {
                BattleAnim_PlaySoundEffect2();
                state->showingCommandOptions = 0;
                state->actionDelayTimer = 0;
                state->selectedCommandOption = 3;
            }
        }
    }
}

/**
 * Pokemon (switch) menu, every frame: L goes back to the command menu, holding
 * R shows the party list, and the other buttons go to
 * BattleMenu_HandleSwitchButtons. Stadium 0 counterpart of Stadium 1's
 * BattleScene_HandlePlayerPartySelection, with the two controller pointers
 * kept in locals instead of globals.
 */
void BattleMenu_UpdateSwitchMenu(ActivePokemon* arg0) {
    ActivePokemonState* sp18 = &arg0->state;
    s32 idx;
    Controller* c1;
    Controller* c2;

    if (arg0->side->tagTeamSize == 1) {
        c1 = &gControllers[arg0->side->teamMember[0]->controllerPort];
        c2 = &gControllers[arg0->side->teamMember[0]->controllerPort];
    } else {
        c1 = &gControllers[arg0->side->teamMember[sp18->menuTeamMemberIndex]->controllerPort];
        idx = sp18->menuTeamMemberIndex == 0;
        c2 = &gControllers[arg0->side->teamMember[idx]->controllerPort];
    }

    PortEnh_ComboPickMenu(arg0, 1); // PORT: combo button (enhancement): the switch menu is up
    if (arg0->captionState.active != 0) {
        if (sp18->controller->buttonPressed & 0xE03F) {
            ActivePokemon_ClearCaption(arg0);
        }
    } else if (sp18->selectedCommandOption == 0) {
        sp18->selectedCommandOption = 2;
    } else if ((c1->buttonPressed & 0x20) && (sp18->faintState != 0x10) &&
               !(c1->buttonDown & 0x10) && !(c2->buttonDown & 0x10)) {
        BattleScene_SelectActiveController(arg0);
        BattleAnim_PlaySoundEffect3();
        sp18->selectedCommandOption = 0;
    } else {
        sp18->showingCommandOptions = 0;
        if ((c1->buttonDown & 0x10) || (c2->buttonDown & 0x10)) {
            if ((c1->buttonPressed & 0x10) || (c2->buttonPressed & 0x10)) {
                BattleAnim_PlaySoundEffect1();
            }
            sp18->showingCommandOptions = 1;
        }
        BattleMenu_HandleSwitchButtons(arg0, (s8*)sp18->controller);
    }
}

void BattleMenu_UpdateSwitchMenu(ActivePokemon* active_pokemon);
/**
 * When the player's Pokemon has fainted (state 0x10 at +0x2E), runs the forced
 * Pokemon menu (no L to go back) for its replacement and returns 1; returns 0
 * otherwise, so the normal command menu runs.
 */
s32 BattleScene_HandlePlayerFaintedSwitch(ActivePokemon* arg0, ActivePokemon* arg1) {
    Controller* c1; // PORT: was u8* into gControllers (gControllers) with the N64 stride 0x24
    Controller* c2;
    BattleSide* team; // PORT: was s8*
    ActivePokemonState* state = &arg0->state;
    ActivePokemonState* other = &arg1->state;

    if (arg0->side->tagTeamSize == 1) {
        c1 = c2 = &gControllers[arg0->side->teamMember[0]->controllerPort];
    } else {
        team = arg0->side;
        c1 = &gControllers[team->teamMember[0]->controllerPort];
        c2 = &gControllers[team->teamMember[1]->controllerPort];
    }
    if ((state->faintState == 0x10) && (other->faintState == 0x10)) {
        if (state->selectedCommandOption == 3) {
            BattleScene_ApplyForcedActionDelay((s8*)arg0);
            return 1;
        }
        state->selectedCommand = 2;
        state->selectedCommandOption = 2;
        BattleMenu_UpdateSwitchMenu(arg0);
        return 1;
    }
    if (state->faintState == 0x10) {
        state->selectedCommand = 2;
        state->selectedCommandOption = 2;
        other->selectedCommandOption = 3;
        other->selectedCommand = 1;
        BattleMenu_TakeControlOnCButtonPress(arg0, c1, c2, arg0->side->tagTeamSize);
        BattleMenu_UpdateSwitchMenu(arg0);
        return 1;
    }
    return 0;
}

/*
 * Stadium 0 counterpart of Stadium 1's BattleScene_ForfeitPrompt, with the two
 * controller pointers kept in locals instead of globals.
 */
/**
 * Surrender prompt (こうさんしますか？ いいえ はい, opened with Start): the D-pad moves the cursor and A on はい
 * makes the other side the winner, A on いいえ closes it. Closes when the other side has the prompt
 * open. Ran in play when 1P pressed Start.
 */
void BattleMenu_UpdateSurrenderPrompt(ActivePokemon* arg0) {
    ActivePokemonState* sp18 = &arg0->state;
    ActivePokemonState* temp_a0 = &sActivePokemon[BattleScene_GetParticipantSideIndex(arg0) == 0]->state;
    Controller* c1;
    Controller* c2;

    if (arg0->side->tagTeamSize == 1) {
        c1 = &gControllers[arg0->side->teamMember[0]->controllerPort];
        c2 = &gControllers[arg0->side->teamMember[0]->controllerPort];
    } else {
        c1 = &gControllers[arg0->side->teamMember[0]->controllerPort];
        c2 = &gControllers[arg0->side->teamMember[1]->controllerPort];
    }

    if (temp_a0->selectedCommandOption == 4) {
        sp18->selectedCommandOption = 0;
        sp18->selectedCommand = 0;
        return;
    }

    if (sp18->selectedCommandOption != 4) {
        sp18->surrenderCursor = 0;
    }

    sp18->selectedCommandOption = 4;

    if ((c1->buttonPressed & 0x200) || (c2->buttonPressed & 0x200)) {
        sp18->surrenderCursor = 0;
        Audio_PlaySoundEffectById(1);
    }

    if ((c1->buttonPressed & 0x100) || (c2->buttonPressed & 0x100)) {
        sp18->surrenderCursor = 1;
        Audio_PlaySoundEffectById(1);
    }

    if ((sp18->surrenderCursor == 1) && ((c1->buttonPressed & 0x8000) || (c2->buttonPressed & 0x8000))) {
        Audio_PlaySoundEffectById(2);
        sBattleScene.scene->winner = (BattleScene_GetParticipantSideIndex(arg0) == 0) + 1;
    } else if ((sp18->surrenderCursor == 0) && ((c1->buttonPressed & 0x8000) || (c2->buttonPressed & 0x8000))) {
        sp18->selectedCommandOption = 0;
        sp18->selectedCommand = 0;
        Audio_PlaySoundEffectById(3);
    }
}

void BattleAnim_PlaySoundEffect2(void);

/**
 * Reads the buttons of the Pokemon's controller(s) (both trainers in a tag battle) into its
 * command state: A sets 1, B sets 2 and lets the partner take control, Start sets 3. A, B
 * or Start (when the other side isn't in state 4) also calls BattleAnim_PlaySoundEffect2.
 * @unverified Name guessed from the code.
 */
// PORT: debug aid for reaching later tournament rounds (launcher: Files & help with Debug on, or PORT_DEBUG_WEAK_COM=1): the opposing
// non-human side is left with its shown Pokémon at 1 HP and the rest at 0, so one hit wins the round (the
// player-agent trick from the emulator: setting every Pokémon to 1 HP hung at the send-out).
static void Port_Debug_WeakenCom(ActivePokemon* active_pokemon) {
    ActivePokemon* foe;
    s32 i;

    // isHuman is 1 for a player and 2 (Free Battle) or 3 (tournament templates) for the COM: bit 1 marks the COM, as
    // the battle code itself tests it (turn_actions.c). Testing it for zero never matched, so the aid never ran.
    if (!Port_DebugWeakCom() || (active_pokemon->teamRoster->isHuman & 2)) {
        return;
    }
    foe = sActivePokemon[BattleScene_GetParticipantSideIndex(active_pokemon) == 0];
    if (!(foe->teamRoster->isHuman & 2) || foe->side->displayMon == NULL) {
        return;
    }
    // the battle's own HP is the active Pokémon's state.runtime.hp (damage.c subtracts from it); the roster entries
    // only follow it for the HUD, so setting those alone showed 1 HP while a hit still left the foe standing
    if (foe->state.runtime.hp > 1) {
        foe->state.runtime.hp = 1;
    }
    for (i = 0; i < 6; i++) {
        BattleMon* mon = &foe->teamRoster->pokemonPicked[i];
        if (mon == foe->side->displayMon) {
            if (mon->hp > 1) {
                mon->hp = 1;
            }
        } else {
            mon->hp = 0;
        }
    }
}

void BattleMenu_ReadCommandButtons(ActivePokemon* active_pokemon) {
    ActivePokemonState* state = &active_pokemon->state;
    ActivePokemonState* other = &sActivePokemon[BattleScene_GetParticipantSideIndex(active_pokemon) == 0]->state;
    Controller* c1; // PORT: was u8* into gControllers (gControllers) with the N64 stride 0x24
    Controller* c2;
    BattleSide* team; // PORT: was s8*
    s32 buttons;

    Port_Debug_WeakenCom(active_pokemon);
    if (M2C_FIELD(state, s32*, 0x10) != 0) {
        return;
    }
    if (active_pokemon->side->tagTeamSize == 1U) {
        c1 = c2 = &gControllers[active_pokemon->side->teamMember[0]->controllerPort];
    } else {
        team = active_pokemon->side;
        c1 = &gControllers[team->teamMember[0]->controllerPort];
        c2 = &gControllers[team->teamMember[1]->controllerPort];
    }
    if (M2C_FIELD(state->controller, u16*, 8) & 0x8000) {
        M2C_FIELD(state, s32*, 4) = 1;
    } else {
        buttons = M2C_FIELD(c2, u16*, 8) | M2C_FIELD(c1, u16*, 8);
        if (buttons & 0x4000) {
            M2C_FIELD(state, s32*, 4) = 2;
            BattleMenu_TakeControlOnBPress(active_pokemon, c1, c2, active_pokemon->side->tagTeamSize);
        } else if (buttons & 0x1000) {
            M2C_FIELD(state, s32*, 4) = 3;
        } else {
            M2C_FIELD(state, s32*, 4) = 0;
        }
    }
    buttons = M2C_FIELD(c2, u16*, 8) | M2C_FIELD(c1, u16*, 8);
    if ((buttons & 0x8000) || (buttons & 0x4000) || ((buttons & 0x1000) && (M2C_FIELD(other, s32*, 0x10) != 4))) {
        BattleAnim_PlaySoundEffect2();
    }
}

s32 BattleMenu_WaitForLAfterCommit(ActivePokemon*);

void BattleMenu_ReadCommandButtons(ActivePokemon* active_pokemon);
void BattleMenu_UpdateSwitchMenu(ActivePokemon* active_pokemon);
void BattleMenu_UpdateSurrenderPrompt(ActivePokemon* active_pokemon);
/**
 * Reads the player's command menu input for this turn. Returns 1 once an action has been
 * chosen.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (164 of the moves).
 * @unverified Name from Stadium 1.
 */
s32 BattleScene_HandlePlayerActionInput(ActivePokemon* arg0) {
    ActivePokemonState* opponent_state = &sActivePokemon[BattleScene_GetParticipantSideIndex(arg0) == 0]->state;

    if (opponent_state->faintState == 0x10) {
        if (BattleScene_ApplyForcedActionDelay(arg0) != 0) {
            return 1;
        }
    } else if (BattleMenu_WaitForLAfterCommit(arg0) != 0) {
        return 1;
    }

    BattleMenu_ReadCommandButtons(arg0);

    switch (arg0->state.selectedCommand) {
        case 2:
            BattleMenu_UpdateSwitchMenu(arg0);
            return 1;

        case 3:
            BattleMenu_UpdateSurrenderPrompt(arg0);
            return 1;

        case 1:
            break;
    }
    return 0;
}

/**
 * Collects the human player's action for the turn: handles a fainted switch, otherwise
 * reads the command menu unless the Pokémon is locked into a move, in which case the
 * repeat is confirmed.
 */
void BattleScene_CollectPlayerAction(ActivePokemon* arg0, ActivePokemon* arg1) {
    UNUSED s32 pad; // FAKE: stack padding
    BattleMonRuntime* sp20 = &arg0->state.runtime;
    BattleMonRuntime* sp1C = &arg1->state.runtime;

    PortEnh_PlayerCommandBegin(arg0, arg1); // PORT: order queueing (enhancement): a queued order presses its buttons
    if (BattleScene_HandlePlayerFaintedSwitch(arg0, arg1) == 0) {
        if (!(sp20->volatileStatusFlags & 0x60)) {
            sp20->immobilizedReason &= ~8;
            sp1C->immobilizedReason &= ~8;
            if (!(sp20->immobilizedReason & 0x12)) {
                if (BattleScene_HandlePlayerActionInput(arg0) == 0) {
                    if (!(sp20->statusCondition & 0x27)) {
                        if (!(sp20->immobilizedReason & 0x21)) {
                            if (sp1C->immobilizedReason & 0x20) {
                                BattleScene_HandlePlayerMoveSelectionLocked(arg0, arg0->state.controller);
                                sp20->usedMove = 0xFF;
                            } else {
                                BattleScene_HandlePlayerMoveSelection(arg0);
                            }
                        } else {
                            BattleScene_HandlePlayerMoveSelectionLocked(arg0, arg0->state.controller);
                        }
                    } else {
                        BattleScene_HandlePlayerMoveSelectionLocked(arg0, arg0->state.controller);
                    }
                }
            } else {
                BattleScene_ConfirmForcedMoveRepeat(arg0);
            }
        } else {
            BattleScene_ConfirmForcedMoveRepeat(arg0);
        }
    }
    PortEnh_PlayerCommandEnd(arg0); // PORT: order queueing: the pressed buttons are taken back
}

/**
 * Returns 1 when none of the Pokemon's non-disabled moves has PP left, so it
 * must use Struggle (move slot 4); 0 otherwise.
 */
s32 BattleMenu_MustStruggle(ActivePokemon* arg0) {
    u8* mon = ((u8*)&arg0->state.runtime.unk_00);
    s32 pp = 0;
    s32 disabled;

    if (arg0->state.runtime.disabledMoveState != 0) {
        disabled = mon[0x52] >> 4;
        if (disabled != 0) {
            pp = mon[0x32] & 0x3F;
        }
        if (disabled != 1) {
            pp |= mon[0x33] & 0x3F;
        }
        if (disabled != 2) {
            pp |= mon[0x34] & 0x3F;
        }
        if (disabled != 3) {
            pp |= mon[0x35] & 0x3F;
        }
    } else {
        pp = mon[0x32] & 0x3F;
        pp |= mon[0x33] & 0x3F;
        pp |= mon[0x34] & 0x3F;
        pp |= mon[0x35] & 0x3F;
    }
    if (pp == 0) {
        return 1;
    }
    return 0;
}

/**
 * When the COM's Pokemon has fainted, asks the COM for a replacement at frame 60
 * of the command timer (BattleAi_ChooseTurnAction returns 4 + party slot) and
 * returns 1; returns 0 otherwise. Seen in game: after Pinsir fainted the COM
 * returned 9 and Gengar (party slot 5) came out.
 */
s32 BattleScene_HandleCpuFaintedSwitch(ActivePokemon* arg0, ActivePokemon* arg1) {
    ActivePokemonState* state = &arg0->state;
    ActivePokemonState* other = &arg1->state;
    s32 pad[2]; // FAKE

    if ((state->faintState == 0x10) && (other->faintState == 0x10)) {
        if (state->selectedCommandOption == 3) {
            BattleScene_ApplyForcedActionDelay((s8*)arg0);
            return 1;
        }
        state->selectedCommand = 2;
        state->selectedCommandOption = 2;
        if (D_FLT_82199EB0 == 60.0f) {
            BattleAnim_PlaySoundEffect2();
            D_82199EB8 = BattleAi_ChooseTurnAction(&arg0->state.runtime, &arg1->state.runtime, state->rosterIndex, other->rosterIndex, arg1->teamRoster);
            state->showingCommandOptions = 0;
            state->actionChosen = D_82199EB8 - 4;
            state->actionDelayTimer = 0;
            state->selectedCommandOption = 3;
            state->selectedCommand = 2;
        }
        return 1;
    }
    if (state->faintState == 0x10) {
        state->selectedCommand = 2;
        state->selectedCommandOption = 2;
        other->selectedCommandOption = 3;
        other->selectedCommand = 1;
        if (D_FLT_82199EB0 == 60.0f) {
            BattleAnim_PlaySoundEffect2();
            D_82199EB8 = BattleAi_ChooseTurnAction(&arg0->state.runtime, &arg1->state.runtime, state->rosterIndex, other->rosterIndex, arg1->teamRoster);
            state->showingCommandOptions = 0;
            state->actionChosen = D_82199EB8 - 4;
            state->actionDelayTimer = 0;
            state->selectedCommandOption = 3;
            state->selectedCommand = 2;
        }
        return 1;
    }
    return 0;
}

/**
 * Locks in a COM Pokémon's forced repeat of its current move after the usual delay.
 * Not reached in play (2026-11-13): did not run in the 165-move battle sweep (each move used once,
 * from the command menu to the end of its turn) or in a tour of the menus and a COM battle.
 * @unverified Name from Stadium 1.
 */
void BattleScene_CompleteCpuForcedAction(ActivePokemon* arg0, UNUSED ActivePokemon* arg1) {
    ActivePokemonState* ptr = &arg0->state;

    BattleScene_ApplyForcedActionDelay(arg0);
    ptr->moveSelectionLocked = 1;
    ptr->selectedCommand = 1;
    ptr->selectedMoveIndex = ptr->moveIndex;
    ptr->selectedCommandOption = 3;
}

/**
 * The COM cannot pick a move this turn (asleep or frozen, recharging or locked
 * in, or held by the opponent's trapping move): after the usual 30/90-frame
 * delays it confirms Fight with the current move slot. Seen in game with the
 * COM asleep.
 */
void BattleScene_AutoConfirmCpuMove(ActivePokemon* arg0, ActivePokemon* arg1) {
    ActivePokemonState* sp20 = &arg1->state;
    ActivePokemonState* sp1C = &arg0->state;

    BattleScene_ApplyForcedActionDelay(arg0);
    sp1C->moveSelectionLocked = 1;

    if ((D_82199EB0 == 30.0f) && (D_82199EB8 < 4)) {
        BattleAnim_PlaySoundEffect2();
    }

    if ((D_82199EB8 < 4) && (D_82199EB0 >= 30.0f)) {
        sp1C->selectedCommandOption = 1;
        sp1C->selectedCommand = 1;
    }

    if (((D_82199EB0 >= 90.0f) || ((sp20->selectedCommandOption == 3) && (D_82199EB0 >= 10.0f))) && (D_82199EB8 < 4)) {
        BattleAnim_PlaySoundEffect2();
        sp1C->selectedCommand = 1;
        sp1C->selectedCommandOption = 3;
        sp1C->selectedMoveIndex = sp1C->moveIndex;
    }
}

s32 BattleMenu_MustStruggle(ActivePokemon* arg0);
/**
 * Applies the COM's chosen move (a slot under 4) on its thinking timer: at frame 30 it
 * opens Fight with a sound, and at frame 90 (or 10 once the player has locked in) it picks
 * the move, or Struggle when no move has PP.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (5 of the moves).
 * @unverified Name from Stadium 1.
 */
void BattleScene_ApplyCpuChoice(ActivePokemon* arg0, ActivePokemon* arg1) {
    ActivePokemonState* sp18;
    ActivePokemonState* sp14;
    s32 var_v0;

    sp18 = &arg0->state;
    sp14 = &arg1->state;

    if ((D_82199EB0 == 30.0f) && (D_82199EB8 < 4)) {
        BattleAnim_PlaySoundEffect2();
    }

    if (D_82199EB8 < 4) {
        if (D_82199EB0 >= 30.0f) {
            sp18->selectedCommandOption = 1;
            sp18->selectedCommand = 1;
        }
    }

    if ((D_82199EB0 >= 90.0f) || ((sp14->selectedCommandOption == 3) && (D_82199EB0 >= 10.0f))) {
        if (D_82199EB8 < 4) {
            BattleAnim_PlaySoundEffect2();
            sp18->selectedCommand = 1;
            sp18->selectedCommandOption = 3;
            if (BattleMenu_MustStruggle(arg0) != 0) {
                sp18->moveIndex = 4;
                sp18->selectedMoveIndex = 4;
            } else {
                var_v0 = D_82199EB8;
                sp18->moveIndex = var_v0;
                sp18->selectedMoveIndex = var_v0;
            }
        }
    }
}

/**
 * Applies the COM's choice once its thinking delay is over when the choice is a switch
 * (4 or more). Returns 1 if it applied one.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (11 of the moves).
 * @unverified Name from Stadium 1.
 */
s32 BattleScene_ApplyCpuSwitchChoice(ActivePokemon* arg0, ActivePokemon* arg1) {
    ActivePokemonState* sp1C = &arg0->state;
    ActivePokemonState* sp18 = &arg1->state;

    if ((D_82199EB0 == 30.0f) && (D_82199EB8 >= 4)) {
        BattleAnim_PlaySoundEffect2();
    }

    if (D_82199EB0 >= 30.0f) {
        if (D_82199EB8 >= 4) {
            sp1C->selectedCommandOption = 2;
            sp1C->selectedCommand = 2;
        }
    }

    if ((D_82199EB0 >= 90.0f) || ((sp18->selectedCommandOption == 3) && (D_82199EB0 >= 10.0f))) {
        if (D_82199EB8 >= 4) {
            BattleAnim_PlaySoundEffect2();
            sp1C->showingCommandOptions = 0;
            sp1C->actionChosen = D_82199EB8 - 4;
            sp1C->actionDelayTimer = 0;
            sp1C->selectedCommandOption = 3;
            sp1C->selectedCommand = 2;
        }
    }

    if (D_82199EB8 >= 4) {
        return 1;
    }
    return 0;
}

extern f32 D_84390120;
extern s32 D_8439013C;
extern s32 D_84390138;
extern s32 D_82199EBC;
/**
 * On the first frame of the COM's thinking delay, runs the COM AI once to pick its turn
 * action.
 * Seen in play (2026-11-13): ran in the 165-move battle sweep (11 of the moves).
 * @unverified Name from Stadium 1.
 */
void BattleScene_TriggerCpuChoice(BattleMonRuntime* arg0, BattleMonRuntime* arg1, s8* arg2, s8* arg3, ActivePokemon* arg4) { // PORT: arg0 was s32 PORT: arg1 was s32
    if (D_FLT_82199EB0 == 1.0f) {
        if (D_82199EBC == 0) {
            D_82199EBC = 1;
            D_82199EB8 = BattleAi_ChooseTurnAction((BattleMonRuntime*)arg0, (BattleMonRuntime*)arg1, M2C_FIELD(arg2, s32*, 8), M2C_FIELD(arg3, s32*, 8), arg4->teamRoster);
        }
    }
}

extern f32 D_82199EB0;
extern s32 D_82199EBC;
/**
 * Collects the COM's action for the turn: handles a fainted switch, otherwise runs the COM
 * AI and applies its move or switch, or confirms a forced repeat.
 */
s32 BattleScene_CollectCpuAction(ActivePokemon* arg0, ActivePokemon* arg1) {
    BattleMonRuntime* sp34 = &arg0->state.runtime;
    BattleMonRuntime* sp30 = &arg1->state.runtime;
    ActivePokemonState* sp2C = &arg0->state;
    ActivePokemonState* sp28 = &arg1->state;

    if (BattleScene_HandleCpuFaintedSwitch(arg0, arg1) != 0) {
        return 0;
    }

    if (!(sp34->volatileStatusFlags & 0x60)) {
        sp34->immobilizedReason &= ~8;
        sp30->immobilizedReason &= ~8;

        if (!(sp34->immobilizedReason & 0x12)) {
            if (BattleScene_ApplyForcedActionDelay(arg0) != 0) {
                return 0;
            }

            if (D_82199EB0 == 0.0f) {
                D_82199EBC = 0;
                return 0;
            }

            BattleScene_TriggerCpuChoice(sp34, sp30, sp2C, sp28, arg1);

            if (BattleScene_ApplyCpuSwitchChoice(arg0, arg1) != 0) {
                return 0;
            }

            if (!(sp34->statusCondition & 0x27)) {
                if (!(sp34->immobilizedReason & 0x21)) {
                    if (sp30->immobilizedReason & 0x20) {
                        BattleScene_AutoConfirmCpuMove(arg0, arg1);
                        sp34->usedMove = 0xFF;
                    } else if (BattleScene_ApplyForcedActionDelay(arg0) != 0) {
                        return 0;
                    } else {
                        if (D_82199EB0 == 0.0f) {
                            D_82199EBC = 0;
                            return 0;
                        }
                        BattleScene_TriggerCpuChoice(sp34, sp30, sp2C, sp28, arg1);
                        BattleScene_ApplyCpuChoice(arg0, arg1);
                    }
                } else {
                    BattleScene_AutoConfirmCpuMove(arg0, arg1);
                }
            } else {
                BattleScene_AutoConfirmCpuMove(arg0, arg1);
            }
        } else {
            BattleScene_CompleteCpuForcedAction(arg0, arg1);
        }
    } else {
        BattleScene_CompleteCpuForcedAction(arg0, arg1);
    }

    return 0;
}

/**
 * Sets bit 0 of both Pokemon's thumbnail flag bytes (0x865 and the byte at 0x9CC + 1).
 * PORT: rewritten with fields (the decomp's raw N64 offsets and 4-byte pointer strides are wrong on the host).
 * @unverified Name guessed from the code.
 */
void BattleDebug_SetThumbnailFlagBothSides(void) {
    s32 i;

    for (i = 0; i < 2; i++) {
        ((u8*)sActivePokemon[i]->thumbnail.camera)[1] |= 1;
        sActivePokemon[i]->thumbnail.displayObject.node.flags |= 1;
    }
}

/**
 * Clears bit 0 of both Pokemon's thumbnail flag bytes (0x865 and the byte at 0x9CC + 1).
 * PORT: rewritten with fields, as above.
 * @unverified Name guessed from the code.
 */
void BattleDebug_ClearThumbnailFlagBothSides(void) {
    s32 i;

    for (i = 0; i < 2; i++) {
        ((u8*)sActivePokemon[i]->thumbnail.camera)[1] &= ~1;
        sActivePokemon[i]->thumbnail.displayObject.node.flags &= ~1;
    }
}

typedef struct DemoInput8210E3C0 {
    /* 0x0 */ u16 frames;
    /* 0x2 */ u16 pressed;
    /* 0x4 */ u16 down;
} DemoInput8210E3C0;
extern DemoInput8210E3C0 D_8218ABB8[];
extern Controller D_82199EC8[];
extern s32 D_82199F10[];
extern s32 D_82199F18[];
/**
 * Feeds the scripted controller input for the current side (D_8218ABB8: frames,
 * pressed, held), as used by the demo battles.
 * Seen in play (2026-11-13) (title-screen demo battle, left idle after boot: Lapras vs Zapdos, then
 * Ditto and Jynx): ran for both sides on the demo's first turn, returning 0 for side 0 and 1 for
 * side 1. It did not run in the 165-move or Metronome Free Battle sweeps.
 */
void BattleDemo_PlayScriptedInput(ActivePokemon* arg0) { // PORT: arg0 was passed through a0
    s32 i = BattleScene_GetParticipantSideIndex(arg0);
    Controller* c = &D_82199EC8[i];

    c->buttonPressed = 0;
    if (D_82199F18[i] == 0) {
        if ((D_82199F18[i] = D_8218ABB8[D_82199F10[i]].frames) != 0) {
            c->buttonPressed = D_8218ABB8[D_82199F10[i]].pressed;
            c->buttonDown = D_8218ABB8[D_82199F10[i]++].down;
        }
    }
    if (D_82199F18[i] > 0) {
        D_82199F18[i]--;
    }
}

void BattleDemo_PlayScriptedInput(ActivePokemon* arg0);
/**
 * Runs the scripted input, then locks move selection when a volatile or trapping
 * state forces the move.
 * Seen in play (2026-11-13) (title-screen demo battle, left idle after boot): ran for both sides on
 * the demo's first turn, each time just before BattleDemo_PlayScriptedInput. It did not run in
 * 165-move or Metronome Free Battles.
 * @unverified Name and comment guessed from the code.
 */
void Battle_PrepareTurnInput(ActivePokemon* arg0, ActivePokemon* arg1) {
    BattleMonRuntime* temp_v0 = &arg0->state.runtime;
    BattleMonRuntime* temp_v1 = &arg1->state.runtime;

    BattleDemo_PlayScriptedInput(arg0); // PORT: arg1 was ignored
    if (!(temp_v0->volatileStatusFlags & 0x60)) {
        temp_v0->immobilizedReason &= ~8;
        temp_v1->immobilizedReason &= ~8;
        if (temp_v0->immobilizedReason & 0x12) {
            arg0->state.moveSelectionLocked = 1;
        }
    } else {
        arg0->state.moveSelectionLocked = 1;
    }
}

extern s32 D_82199F20;
extern u8 D_82199DFC[];
extern u8 D_82199E0C[];
extern s32 D_82199F10[2];
extern s32 D_82199F18[2];
void Battle_StartTurn(void);
extern Controller D_82199EC8[];
/**
 * Stadium 0 counterpart of Stadium 1's BattleScene_TickAttractModeInput
 * (debug/attract-mode buttons on controller D_82199EC8).
 * @unverified Name guessed from the code.
 */
void BattleScene_TickAttractModeInput(void) {
    ActivePokemonState* sp24 = &sActivePokemon[0]->state;
    ActivePokemonState* sp20 = &sActivePokemon[1]->state;
    BattleMonRuntime* sp1C = &sActivePokemon[0]->state.runtime;
    BattleMonRuntime* sp18 = &sActivePokemon[1]->state.runtime;
    Controller* cont = &D_82199EC8[0];
    s32 move;
    s32 three = 3; // FAKE

    Battle_PrepareTurnInput(sActivePokemon[0], sActivePokemon[1]);
    Battle_PrepareTurnInput(sActivePokemon[1], sActivePokemon[0]);

    if (cont->buttonPressed & 0x20) {
        BattleDebug_SetThumbnailFlagBothSides();
        BattleThumbnail_TriggerOwnerModelAnimation(sActivePokemon[0]);
        BattleThumbnail_TriggerOwnerModelAnimation(sActivePokemon[1]);
    }

    if (cont->buttonPressed & 0x10) {
        BattleDebug_ClearThumbnailFlagBothSides();
    }

    if (cont->buttonPressed & 0x1000) {
        sp24->selectedCommand = 0;
        sp20->selectedCommand = 0;
        do {
            move = BattleAnim_RandomRange(4);
        } while ((move == D_82199F20) || (move >= 4));
        D_82199F20 = move;

        if (sp24->moveSelectionLocked == 0) {
            sp1C->usedMove = D_82199DFC[D_82199F20];
        }
        sp24->selectedCommandOption = three;

        if (sp20->moveSelectionLocked == 0) {
            sp18->usedMove = D_82199E0C[D_82199F20];
        }
        sp20->selectedCommandOption = three;

        if ((sp24->selectedCommandOption == three) && (sp20->selectedCommandOption == three)) {
            Battle_StartTurn();
        }
    }

    if (cont->buttonPressed & 0x2000) {
        D_82199F10[0] = 0;
        D_82199F18[0] = 0;
        D_82199F10[1] = 0;
        D_82199F18[1] = 0;
    }

    if (cont->buttonPressed & 0x8000) {
        sBattleScene.scene->winner = three;
    }
}

/**
 * Battle_InitParticipantRuntime
 *
 * Calls Battle_InitPokemonRuntimeState(arg0).  The two extra arguments are
 * accepted but not used; the retail code stores them to the stack, which is
 * why the signature declares them.
 * Seen in play (2026-11-13) ran during the opening of a COM Free Battle, before the first command
 * menu.
 * @unverified Name guessed from the code; comment kept.
 */
void Battle_InitParticipantRuntime(ActivePokemon* arg0, s32 arg1, s32 arg2) {
    Battle_InitPokemonRuntimeState(arg0);
}

/*
 * Battle_InitBothParticipants
 *
 * Resets the battle-scene state for both sides:
 *   - runs Battle_InitParticipantRuntime on the active-Pokemon pointers sActivePokemon[0]
 *     and D_82199DE4 (sActivePokemon[1]), passing (0, 1) for the first and (1, 0) for the second
 *     (Battle_InitParticipantRuntime ignores those two arguments);
 *   - calls Battle_ResetTransientRuntimeState(0, 1) and Battle_ResetTransientRuntimeState(1, 0);
 *   - clears the first two words of D_82199F10 and of D_82199F18;
 *   - clears bytes +0 and +4 of D_8219A4F0, sets byte +3 to 0xFF, and clears
 *     the halfwords at +0x1A, +0x1C, +0x1E and +0x20.
 * The meaning of Battle_ResetTransientRuntimeState's arguments and of the cleared fields is not
 * established from this function alone.
 */
extern ActivePokemon* D_82199DE4;
extern s32 D_82199F10[];
extern s32 D_82199F18[];
extern s16 D_8219A4F0[];
void Battle_ResetTransientRuntimeState(s32 arg0, s32 arg1);

/**
 * Initializes both participants and resets the demo input scripts and turn state.
 * Seen in play (2026-11-13) ran during the opening of a COM Free Battle, before the first command
 * menu.
 * @unverified Name and comment guessed from the code.
 */
void Battle_InitBothParticipants(void) {
    Battle_InitParticipantRuntime(sActivePokemon[0], 0, 1);
    Battle_InitParticipantRuntime(D_82199DE4, 1, 0);
    Battle_ResetTransientRuntimeState(0, 1);
    Battle_ResetTransientRuntimeState(1, 0);
    D_82199F10[0] = 0;
    D_82199F18[0] = 0;
    D_82199F10[1] = 0;
    D_82199F18[1] = 0;
    ((u8*)D_8219A4F0)[0] = 0;
    ((u8*)D_8219A4F0)[4] = 0;
    ((u8*)D_8219A4F0)[3] = 0xFF;
    D_8219A4F0[0xE] = 0;
    D_8219A4F0[0xD] = 0;
    D_8219A4F0[0xF] = 0;
    D_8219A4F0[0x10] = 0;
}

s32 BattleScene_CollectCpuAction(ActivePokemon* arg0, ActivePokemon* arg1); // PORT: signature from the definition (fragments/battle/command_menu.c)
void BattleScene_CollectPlayerAction(ActivePokemon*, ActivePokemon*);
void BattleScene_InitializeSwitchActions(void);
void Battle_StartTurn(void);
extern u16 D_82199F24;

/**
 * Gets both sides' actions for the turn: the COM AI for a COM side (party flag
 * bit 1), the player's command input otherwise.
 */
void Battle_ChooseActions(void) {
    ActivePokemonState* state0 = &sActivePokemon[0]->state;
    ActivePokemonState* state1 = &sActivePokemon[1]->state;

    if (sActivePokemon[0]->teamRoster->isHuman & 2 /* PORT: first byte of the roster */) {
        D_82199F24 = sBattleDamage;
        BattleScene_CollectCpuAction(sActivePokemon[0], sActivePokemon[1]);
        sBattleDamage = D_82199F24;
    } else {
        BattleScene_CollectPlayerAction(sActivePokemon[0], sActivePokemon[1]);
    }
    if (sActivePokemon[1]->teamRoster->isHuman & 2 /* PORT: first byte of the roster */) {
        D_82199F24 = sBattleDamage;
        BattleScene_CollectCpuAction(sActivePokemon[1], sActivePokemon[0]);
        sBattleDamage = D_82199F24;
    } else {
        BattleScene_CollectPlayerAction(sActivePokemon[1], sActivePokemon[0]);
    }
    if ((state0->selectedCommandOption == 3) && (state1->selectedCommandOption == 3)) {
        if (state0->selectedCommand == 2) {
            BattleMenu_CommitSwitchSelection((s8*)sActivePokemon[0]);
        } else {
            BattleMenu_CommitMoveSelection(sActivePokemon[0]);
        }
        if (state1->selectedCommand == 2) {
            BattleMenu_CommitSwitchSelection((s8*)sActivePokemon[1]);
        } else {
            BattleMenu_CommitMoveSelection(sActivePokemon[1]);
        }
        if ((state0->selectedCommand == 2) || (state1->selectedCommand == 2)) {
            BattleScene_InitializeSwitchActions();
            return;
        }
        Battle_StartTurn();
    }
}

void BattleScene_TickAttractModeInput(void);
void Battle_ChooseActions(void);

/**
 * Clears unlocked move selections, then picks the action-choice routine for the
 * battle mode.
 */
void Battle_ChooseActionsForMode(void) {
    ActivePokemonState* state0 = &sActivePokemon[0]->state;
    ActivePokemonState* state1 = &sActivePokemon[1]->state;

    if (state0->moveSelectionLocked != 1) {
        state0->moveSelectionLocked = 0;
    }
    if (state1->moveSelectionLocked != 1) {
        state1->moveSelectionLocked = 0;
    }
    switch (sBattleScene.scene->mode) {
        case 1:
            Battle_ChooseActions();
            break;
        case 5:
            BattleScene_TickAttractModeInput();
            break;
    }
    BattleMenu_TickCommandTimer();
}
