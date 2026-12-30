// Level adjustment (hippodrome-utils docs/specs/LEVEL_ADJUSTMENT.md; off by default): on the entry screen, with the
// L50-55 or L1-30 rules (tournaments, and Free Battle with those rules), a Game Boy Pokémon whose level is outside the
// rule's range is levelled to fit instead of being greyed out:
// - L50-55 (Lv. 50 to 55, three of them adding up to 155 at most): below 50 it goes up to 50; above 55 down to 51
//   (155 / 3), or its minimum obtainable level when that is higher (Dragonite: 55).
// - L1-30: above 30 it goes down to 30.
// It stays greyed out (the game's own replace-with-a-rental flow) when its minimum obtainable level is above the
// rule's limit, or when it knows a move it can only have learnt by level-up above the new level; the panel under the
// team list then says why (hu_la_adjust in hippodrome-utils decides all of it).
//
// Only the entry screen's copy of the team changes (FreeBattle_LoadGbTeams copies the carts' parties and the saved
// decks into FreeBattleScreen.teams each time the screen opens): the level, the experience (the new level's first
// point: Zero works the level out from it again before each battle) and the stats, worked out again with Zero's own
// formula (Pokemon_CalcStat) from the same DVs and Stat Exp. The carts and the N64 save are never written.
// The rental tables are already in range. Compiled with the game code.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "game_state.h"
#include "gb_data.h"
#include "variables.h"
#include "text_lookup.h"

#include "enhancements.h"
#include "battle_enhancements.h"
#include "enh_draw.h"
#include "fragments/free_battle_setup/free_battle_setup.h"

#include <hippodrome/level_adjustment.h>

extern SpeciesInfo D_80064C5C[];

#define LA_MAX_RECORDS (32 * 6) // FreeBattleScreen.teams: 32 teams of 6

typedef struct LaRecord {
    const BattleMon* mon; // the entry screen's copy
    u8 fromLevel;
    hu_la_result result;
} LaRecord;

static LaRecord sRecords[LA_MAX_RECORDS];
static s32 sRecordCount;

static s32 PortEnh_LaLog(void) {
    static s32 sLog = -1;
    if (sLog < 0) {
        const char* v = getenv("PORT_ENH_LOG");
        sLog = (v != NULL && *v != '\0' && *v != '0');
    }
    return sLog;
}

static const char* Str(const char* id, const char* en) {
    const char* t = Port_Text_LookupId(id);
    if (t != NULL && *t != '\0') return t;
    return (Port_Text_GetLanguage() == PORT_LANG_ORIGINAL) ? Port_Text_KanaOr(id, en) : en;
}

static const char* SpeciesName(u8 species) {
    return (species >= 1 && species <= 151) ? Port_Text_Display(D_80064C5C[species - 1].name) : "";
}

static const char* MoveName(u16 move) {
    return (move >= 1 && move <= 165) ? Port_Text_Display(D_8006A9D4[move - 1].name) : "";
}

static s32 PortEnh_LaRules(s32 rule_category, hu_la_rules* rules) {
    memset(rules, 0, sizeof *rules);
    rules->brought = 3;
    rules->jp_blue = true; // Zero takes Japanese Gen I carts, so Japanese Blue's in-game trades count
    if (rule_category == 1) {
        rules->min_level = 50;
        rules->max_level = 55;
        rules->level_cap = 155;
        return 1;
    }
    if (rule_category == 2) {
        rules->min_level = 1;
        rules->max_level = 30;
        return 1;
    }
    return 0;
}

void PortEnh_LevelAdjustReset(void) {
    sRecordCount = 0;
}

s32 PortEnh_LevelAdjustMon(BattleMon* mon, s32 rule_category) {
    hu_la_rules rules;
    hu_la_result r;
    s32 species = mon->species.id;
    u16 oldMaxHp = mon->maxHp;
    u8 from = mon->level;

    if (!Port_Enh_LevelAdjustmentEnabled() || !PortEnh_LaRules(rule_category, &rules) || species < 1 ||
        species > 151) {
        return 0;
    }
    r = hu_la_adjust(&rules, species, mon->level, mon->moves);
    if (r.status == HU_LA_UNCHANGED) {
        return 1;
    }
    if (sRecordCount < LA_MAX_RECORDS) {
        sRecords[sRecordCount].mon = mon;
        sRecords[sRecordCount].fromLevel = from;
        sRecords[sRecordCount].result = r;
        sRecordCount++;
    }
    if (PortEnh_LaLog()) {
        fprintf(stderr, "[level-adjust] rule %d species %d L%d -> status %d L%d (blocking %d: %d@%d %d@%d)\n",
                (int)rule_category, (int)species, (int)from, (int)r.status, (int)r.level, (int)r.blocking_count,
                r.blocking[0], r.blocking_level[0], r.blocking[1], r.blocking_level[1]);
    }
    if (r.status != HU_LA_UP && r.status != HU_LA_DOWN) {
        return 0;
    }
    mon->level = r.level;
    // Zero works the level out from the experience again before each battle (Pokemon_PrepareBattleMon ->
    // Pokemon_RecalcStats), so the copy gets the experience the new level starts at
    mon->exp = Pokemon_ExpForLevel(species, r.level);
    mon->maxHp = Pokemon_CalcStat(STAT_HP, species, mon->statExp[0], mon->level, mon->dvs);
    mon->attack = Pokemon_CalcStat(STAT_ATTACK, species, mon->statExp[1], mon->level, mon->dvs);
    mon->defense = Pokemon_CalcStat(STAT_DEFENSE, species, mon->statExp[2], mon->level, mon->dvs);
    mon->speed = Pokemon_CalcStat(STAT_SPEED, species, mon->statExp[3], mon->level, mon->dvs);
    mon->special = Pokemon_CalcStat(STAT_SPECIAL, species, mon->statExp[4], mon->level, mon->dvs);
    // full HP stays full; otherwise the same share of the new maximum (a fainted Pokémon stays at 0)
    if (mon->hp >= oldMaxHp || oldMaxHp == 0) {
        mon->hp = mon->maxHp;
    } else if (mon->hp > 0) {
        u32 hp = (u32)mon->hp * mon->maxHp / oldMaxHp;
        mon->hp = (u16)(hp > 0 ? hp : 1);
    }
    return 1;
}

static const LaRecord* PortEnh_LaFind(const BattleMon* mon) {
    s32 i;
    for (i = 0; i < sRecordCount; i++) {
        if (sRecords[i].mon == mon) {
            return &sRecords[i];
        }
    }
    return NULL;
}

// One line about a Pokémon of the highlighted team, "" when there is nothing to say.
static void PortEnh_LaLine(const BattleMon* mon, const LaRecord* rec, char* out, size_t n) {
    const hu_la_result* r = &rec->result;
    const char* name = SpeciesName(mon->species.id);
    char moves[160];
    size_t len = 0;
    s32 i;

    out[0] = '\0';
    switch (r->status) {
        case HU_LA_UP:
        case HU_LA_DOWN:
            snprintf(out, n, Str("PORT_LEVEL_ADJUST_CHANGED", "%s: Lv. %d → Lv. %d"), name, rec->fromLevel, r->level);
            break;
        case HU_LA_BLOCKED_MIN:
            snprintf(out, n, Str("PORT_LEVEL_ADJUST_MIN", "%s can't go below Lv. %d (lowest level it can be obtained at)"),
                     name, r->level);
            break;
        case HU_LA_BLOCKED_MOVES:
            moves[0] = '\0';
            for (i = 0; i < r->blocking_count && len < sizeof moves; i++) {
                len += snprintf(moves + len, sizeof moves - len, "%s%s (Lv. %d)", i > 0 ? ", " : "",
                                MoveName(r->blocking[i]), r->blocking_level[i]);
            }
            snprintf(out, n, Str("PORT_LEVEL_ADJUST_MOVES", "%s can't go down to Lv. %d: %s"), name, r->level, moves);
            break;
        default:
            break;
    }
}

// The panel under the team list (state 1, the highlighted team) or under the shortage warning (state 4, the team
// being entered): each levelled Pokémon's old and new level, and why a greyed-out one couldn't be levelled.
void PortEnh_LevelAdjustDraw(FreeBattleEntryScreen* entry) {
    FreeBattleTeam* team;
    char lines[6][256];
    s32 count = 0;
    s32 i;
    f32 size = 16.0f, pad = 6.0f, x, y, w, h;

    if (!Port_Enh_LevelAdjustmentEnabled() || sRecordCount == 0 || entry->teams == NULL ||
        entry->teamList.cursor < 0 || entry->teamList.cursor >= entry->teams->count) {
        return;
    }
    team = (FreeBattleTeam*)entry->teams->items[entry->teamList.cursor];
    if (team == NULL) {
        return;
    }
    for (i = 0; i < 6; i++) {
        const LaRecord* rec = PortEnh_LaFind(&team->slots[i].mon);
        if (rec != NULL && !(team->slots[i].flags & 1)) {
            PortEnh_LaLine(&team->slots[i].mon, rec, lines[count], sizeof lines[count]);
            if (lines[count][0] != '\0') {
                count++;
            }
        }
    }
    if (count == 0) {
        return;
    }
    w = (f32)entry->window.frame.width - 12.0f;
    h = pad * 2.0f + (size + 2.0f) * count;
    x = (f32)entry->window.frame.x + 6.0f;
    y = 470.0f - h;
    Enh_Begin();
    Enh_Rect(x, y, w, h, 0x10, 0x18, 0x40, 0xE0);
    for (i = 0; i < count; i++) {
        Enh_Text(x + 8.0f, y + pad + (size + 2.0f) * i, size, w - 16.0f, lines[i], 0xFF, 0xFF, 0xFF, 0xFF);
    }
    Enh_End();
}
