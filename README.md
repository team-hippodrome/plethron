# Plethron
> plethron (πλέθρον, plural plethra) - (historical units of measure) A former Greek unit of length equal to 100 Greek feet (podes) or 1/6 of a [stadion](https://github.com/team-hippodrome/stadion).

Plethron is a PC port of the Japan-only [**ポケモンスタジアム**](https://bulbapedia.bulbagarden.net/wiki/Pok%C3%A9mon_Stadium_(Japanese)) (Also known as Pokemon Stadium Zero or Pocket Monsters Stadium) using a fork of [libultraship](https://github.com/team-hippodrome/libultraship) and our decomp [pokestadium0](https://github.com/team-hippodrome/pokestadium0). The game is now available to be played in:
- English
- Spanish
- German
- Portuguese
- Korean
- French
- Italian
- Japanese with Kanji

To fix or add a translation, please see the [translation](https://github.com/team-hippodrome/plethron/tree/main/translations) folder.

> **Note:** You must supply your own rom with SHA256 `ed9f7cd7da795467c1e2b08ed1f878ff5aed906eae9ffe252074aef7a6703d8b` to use this port.

<a href="https://quiverlauncher.com/apps/pocket-monsters-stadium-plethron">
  <img src="https://cdn.quiverlauncher.com/v1/badges/pocket-monsters-stadium-plethron/installs.svg" alt="Quiver Launcher installs" height="26" />
</a>

- [**Join our Discord server**](https://discord.gg/tCpZzcFwv8)
- [**Report an issue**](https://github.com/team-hippodrome/plethron/issues/new/choose)
- [**Building Instructions**](https://github.com/team-hippodrome/plethron/blob/main/docs/BUILDING.md)

## Philosophy
Plethron's main goal is *preservation*. Stadium Zero was essentially a training kit for the Nintendo cup tournaments and thus has very little in the way of content. By default all non-graphical enhancements are turned off and we do not plan on adding fixes for the various bits of "jank" in Zero's animations and gameplay (which is more true to gen 1 game boy mechanics than Stadium).

This repo is not intended for excessive modification like our ports of Stadium 1 and 2 in accordance with this mission. 

## Features
- Full transfer pak support for all official version of the Generation 1 games.
- Full translations for supported languages.
- Widescreen support.
- Anti-aliasing.
- Frame interpolation to 60 FPS.
- The analog stick works as the D-pad in every menu (on by default; launcher > Controls > Stick as D-Pad). On a Pokémon's color card (Hue choice, below) it turns the colour instead.
- Combo button for 4-button controllers (off by default; launcher > Enhancements > Quality of Life > Combo button). Map: in battle, hold LZ (left trigger) in the move or Pokémon menu and the face buttons pick as the C buttons (north C-Up, east C-Right, south C-Down, west C-Left), Z is R (Z still cancels a queued order); with more than three Pokémon L is B, R is A and Start is L. In a battle LZ is never Z. The menus then show the buttons in the Button glyphs style you pick on the Aesthetics page (C-button, Nintendo, Xbox, PlayStation). Guard: in battle the C buttons work only while LZ is held.
- Optional enhancements from [hippodrome-utils](https://github.com/team-hippodrome/hippodrome-utils), all off by default (launcher > Enhancements, beside Controls, on four pages: Quality of Life, Gameplay, Stat Exp and Aesthetics; a page's rows scroll once they outgrow the panel):
  - Summary bars: both parties beside the game's picture during battles (HP, status, the moves seen, the opponent's estimated Speed). They need room beside the picture: a 4:3 picture in a wide window, or 16:9 on an ultrawide screen.
  - Trainer memory: the tournament trainers' teams, moves and Speed you have seen, on a C button at the cup select.
  - Hue choice: pick the colour of each Pokémon on the entry screen (エントリーポケモンのせんたく), on the party and rental select.
  - Move descriptions: in the fight menu, hold a D-pad direction to see the type, power, accuracy and description of the move on the C button of that direction (the C buttons still pick the move).
  - Order queueing: press Z while a turn plays out to choose your next move or switch ahead of time; it is entered for you when the command menu comes back.
  - Rental navigation: on the rental grid, B takes the highlighted party Pokémon out (the rest move left), Z / LZ move along the party, Start enters once you have at least three, C-Up / C-Down move a page, C-Right sorts the rentals A-Z in your language (and back), C-Left opens the trainer memory (tournaments).
  - Level adjustment: with the L1-30 or Lv. 50-55 rules, Game Boy Pokémon outside the levels are levelled to fit when you pick them (up to 50, or down to 30, or to 51 for Lv. 50-55 so that three stay within 155), never below the lowest level the Pokémon can be obtained at, nor if its moves would be illegal at the new level, Gold/Silver/Crystal trade-backs counted (a panel under the team list says which). Your save is never changed.
  - Trade-back moves legal: the game's moveset check (an illegal move tints the trainer's name in battle) also accepts moves obtained through the Time Capsule from Gold, Silver or Crystal: a lower level-up level, a TM, a move tutor, an egg move or a move bred from both parents.
  - Stat Exp difficulty (tournaments only; Free Battle keeps the game's own values): a Min and a Max Stat Exp for your rental Pokémon and for the opponents,
- Cheats, all off by default (launcher: tick Debug, then Cheats under Save editor):
  - Stadium battles, ticked per player (1P-4P): Infinite HP, Infinite PP, Status always good, Your moves never miss, Opponent never hits, Always your turn first, Perfect stats, Opponent minimum stats. They change the running battle only, never the N64 save.
  - Game Boy: GameShark codes (`01VVLLHH`) for the cartridge in each Transfer Pak, written to the Game Boy's work RAM while the GB Player runs it. What they change is kept in the cartridge save if you save in the Game Boy game.

---

Part of the [R.A.I.D. (Retro AI Development) Community](https://discord.gg/tCpZzcFwv8)
