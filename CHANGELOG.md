# Changelog

## 1.2.0

- Skeletons met outdoors carry no purse. When a skeleton dies outside (by a road, near a ruin), its gold is removed before its remains are searched; its bones and gear stay. In tombs and ruins its gold is left to TombLoot. A skeleton is an actor whose race EditorID contains "skeleton". New `skeletons` section in the config (on by default, outdoors only, with an exclusion list).

## 1.1.0

- Ghosts carry no purse. Many ghosts (Halldir's Cairn, for one) are built on bandit templates and inherited a bandit's gold. When a ghost dies, its gold is removed before its remains are searched; its gear and ectoplasm stay. A ghost is an actor with the ActorTypeGhost keyword or the "Is Ghost" flag. New `ghosts` section in the config (on by default, with an exclusion list).

## 1.0.0

First release.

- Beasts carry no purse: death items given only to creatures (wolves, bears, sabre cats, horses, dogs, spiders, chaurus, trolls, werewolves, werebears, giants, lurkers, rieklings…) lose their gold; everything else in them stays. Creature inventories (bosses' treasure placed by mod authors) are never touched. Dragons keep their hoard; draugr and dragon priests are left to TombLoot.
- Gold by rank, not by the player's level: 20 gold lists (bandits, Forsworn, Imperial and Stormcloak soldiers, vampires, werewolves, hagravens, necromancers, Falmer, giant camps, dragons, with their bosses) give the same purse at every level, about 30 % less over a whole game, a little more at the start.
- Report in the log: what was changed, and where gold comes from (lists, chests, NPC inventories, death items), with averages at several player levels.
