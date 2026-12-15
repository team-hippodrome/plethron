# Plethron
> plethron (plural plethra) - (historical units of measure) A former Greek unit of length equal to 100 Greek feet (podes) or 1/6 of a [stadion](https://github.com/team-hippodrome/stadion).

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

- [**Join our Discord server**](https://discord.gg/tCpZzcFwv8)
- [**Report an issue**](https://github.com/team-hippodrome/plethron/issues/new/choose)
- [**Building Instructions**](https://github.com/team-hippodrome/plethron/blob/main/docs/BUILDING.md)

## Philosophy
Plethron's main goal is *preservation*. Stadium Zero was essentially a training kit for the Nintendo cup tournaments and thus has very little in the way of content. By default all non-graphical enhancements are turned off and we do not plan on adding fixes for the various bits of "jank" in Zero's animations and gameplay (which is more true to gen 1 game boy mechanics than Stadium).

This repo is not intended for excessive modification like our (future) ports of Stadium 1 and 2 in accordance with this mission. 

## Features
- Full transfer pak support for all official version of the Generation 1 games.
- Full translations for supported languages.
- Widescreen support.
- Anti-aliasing.
- Frame interpolation to 60 FPS.
- The analog stick works as the D-pad in every menu (on by default; launcher > Controls > Stick as D-Pad). On a Pokémon's colour card (Hue choice, below) it turns the colour instead.
- An extra LZ button on the left trigger (Z stays on the right trigger). Zero has no use for it yet; it can be rebound in launcher > Controls.
- Optional enhancements from [hippodrome-utils](https://github.com/team-hippodrome/hippodrome-utils), all off by default (launcher > Graphics > Enhancements):
  - Summary bars: both parties beside the game's picture during battles (HP, status, the moves seen, the opponent's estimated Speed). They need room beside the picture: a 4:3 picture in a wide window, or 16:9 on an ultrawide screen.
  - Trainer memory: the tournament trainers' teams, moves and Speed you have seen, on a C button at the cup select.
  - Hue choice: pick the colour of each Pokémon on the entry screen (エントリーポケモンのせんたく), on the party and rental select: L/R step the hue by 15° on a Pokémon's card, D-pad left/right by exactly 1°, and the stick turns it smoothly (D-pad up/down go through the party on a party row's card) (Z opens one on a party row or a rental), Z goes back to the nickname colour. Saved next to the save file as `.hue`. Off / Restricted / Unrestricted: Restricted keeps to the hues the game itself can give the species (its nickname hue range from the species table), Unrestricted goes all round the colour wheel.
  - Move descriptions: in the fight menu, hold a D-pad direction to see the type, power, accuracy and description of the move on the C button of that direction (the C buttons still pick the move).
  - Order queueing: press Z while a turn plays out to choose your next move or switch ahead of time; it is entered for you when the command menu comes back.
  - Stat Exp difficulty (tournaments only; Free Battle keeps the game's own values): a Min and a Max Stat Exp for your rental Pokémon and for the opponents, each Vanilla (the default: the game's own), Casual, Easy, Medium, Hard, Kaizo (0, 4096, 16384, 36863, 65535 for opponents; the other way round for rentals) or Custom (a slider). Each value is raised to Min and lowered to Max, then the stats are worked out again; DVs are not changed. A Min raised above the Max bumps the Max up (and the other way round). The Speed estimate's trainer memory keeps the setting each estimate was learned under and works it out again with the stat formula when you change it. Launcher > Graphics > Enhancements > Stat Exp.
- Cheats, all off by default (launcher: tick Debug, then Cheats under Save editor):
  - Stadium battles, ticked per player (1P-4P): Infinite HP, Infinite PP, Status always good, Your moves never miss, Opponent never hits, Always your turn first, Perfect stats, Opponent minimum stats. They change the running battle only, never the N64 save.
  - Game Boy: GameShark codes (`01VVLLHH`) for the cartridge in each Transfer Pak, written to the Game Boy's work RAM while the GB Player runs it. What they change is kept in the cartridge save if you save in the Game Boy game.

---

Part of the [R.A.I.D. (Retro AI Development) Community](https://discord.gg/tCpZzcFwv8)

## Verify a release download

For a release with [Minisign](https://jedisct1.github.io/minisign/) signatures, download the package and its matching `.minisig` file into the same directory. Replace `PACKAGE` with the package filename and run the following command.

```sh
minisign -Vm PACKAGE -P RWRr+rK0dKvxwhsCRkosXJqlMER9uDB+5PtCH8ZYp/sZpaWb7y9DpPmi
```

The [Team Hippodrome public key](team-hippodrome.pub) verifies release packages for Stadion, Plethron, and Diaulos. Check that the filename in the verified comment matches the package and version you intended to download.
