# Every Coin Counts

SKSE plugin for Skyrim Anniversary Edition: gold that makes sense. Beasts, ghosts and skeletons met outdoors carry no purse, and the gold of bandits, soldiers and monsters depends on who they are, not on the player's level. No ESP, no Papyrus script; everything is applied in memory at launch, after every other plugin and loot patch.

Part of a small family of "coherent world" mods with Every Crumb Counts (food) and TombLoot (tomb loot).

Copyright (C) 2026 narziel.

## How it works

At data load:

1. **Beasts carry no purse.** Every death item (`DeathItemWolf`, `DeathItemGiant`…) that gives gold is checked: if every NPC that carries it is a creature (its race has `ActorTypeAnimal` or `ActorTypeCreature`, and none of `ActorTypeNPC`, `ActorTypeDragon`, `ActorTypeUndead`; NPCs whose traits come from a template are not counted, their race is a stand-in), its gold is removed. Gold put straight in the death item is replaced by an empty list; a sub-list that gives gold is replaced, in that death item only, by a copy without gold made at launch. Everything else stays. Creature inventories, where mod authors put a boss's treasure, are never touched. The perk lists (Golden Touch, Imperial Luck) are kept.
2. **Gold by rank, not by level.** Each listed gold list (gold only: `LootBanditGold`, `LootBanditGoldBoss`, Forsworn, soldiers, vampires, werewolves, hagravens, necromancers, Falmer, giant camps, dragons) is rewritten with five amounts at level 1, one picked at random. The amounts are centred on the list's own average over a whole game (as the load order set it) times the rarity (0.7 by default), from 0.4 to 1.6 times that.
3. **Ghosts carry no purse.** Many ghosts are built on bandit templates and inherit a bandit's gold, from lists shared with living bandits. A death listener checks only the dead actor: if it is a ghost (`ActorTypeGhost` keyword or "Is Ghost" flag), its gold is removed before its remains are searched; gear and ectoplasm stay. Skeletons met outdoors (a race whose EditorID contains `skeleton`, in an exterior cell) lose their gold the same way; in tombs and ruins it is left to TombLoot. For any other death it returns at once.
4. A report in `Documents/My Games/Skyrim Special Edition/SKSE/EveryCoinCounts.log` lists what was changed, then where gold comes from (lists, chests, NPC inventories, death items) with averages at several player levels.

Never touched: quest rewards, the Thieves Guild and Dark Brotherhood, gold placed by hand, merchants, citizens' pockets, perks, tombs (draugr, dragon priests, Dwemer ruins: TombLoot's domain).

## Config

`Data/SKSE/Plugins/EveryCoinCounts/EveryCoinCounts.json`, commented. Forms are written `"Plugin.esp|0xLOCALID"`; a form whose plugin is not loaded is skipped.

## License

Every Coin Counts is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version. See `COPYING`.

It statically links CommonLibSSE-NG (GPL-3.0-or-later with a Modding Exception), which requires this license, and several MIT/BSD libraries. Their notices are in `THIRD_PARTY_LICENSES.txt`.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

## Building

Requirements: Windows, Visual Studio 2022 (C++ workload), CMake 3.25 or later, and vcpkg with the `VCPKG_ROOT` environment variable set.

1. In `CMakePresets.json`, set `binaryDir` and `FETCHCONTENT_BASE_DIR` to folders on your machine (they point to the author's `G:/Skyrim/_build` folder).
2. Configure and build:
   ```
   cmake --preset vs2022
   cmake --build --preset release
   ```
3. Optional:
   - `cmake --build --preset release --target package_mod` builds the release archive.
   - `cmake --build --preset release --target package_source` builds the source archive from the last commit.
   - `-DECOIN_DEPLOY=ON -DECOIN_DEPLOY_DIR=<your MO2 mod folder>` copies the DLL and the config to a Mod Organizer 2 mod after each build.

## Source layout

```
src/
  main.cpp       loading, SKSE messages
  Config.*       JSON config
  Gold.*         gold in leveled lists, following the engine's rules (average per player level)
  Beasts.*       block A: death items of creatures without gold
  Rank.*         block C: gold lists by rank
  Ghosts.*       ghosts and skeletons met outdoors lose their gold when they die
  Survey.*       report in the log
  Forms.*        "Plugin|0xID" references
```
