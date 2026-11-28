// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#pragma once

// Data/SKSE/Plugins/EveryCoinCounts/EveryCoinCounts.json, read at data load.
struct Config
{
	enum class Survey
	{
		kOff,
		kSummary,  // totals and the largest sources of gold
		kFull      // plus every gold list, race, chest source and NPC source
	};
	// Block A: beasts carry no purse. Death items given only to creatures lose their gold; the rest
	// of their content stays.
	struct Beasts
	{
		bool                     enabled{ true };
		std::vector<std::string> creatureKeywords{ "ActorTypeAnimal", "ActorTypeCreature" };  // race of every user has one
		std::vector<std::string> keepKeywords{ "ActorTypeNPC", "ActorTypeDragon", "ActorTypeUndead" };  // ...and none of these
		std::vector<std::string> include;    // death items always stripped ("Plugin|0xID")
		std::vector<std::string> exclude;    // death items never stripped
		std::vector<std::string> keepLists;  // sub-lists whose gold is never removed (perks: Golden Touch, Imperial Luck)
	};
	Beasts beasts;

	// Block C: gold by rank, not by the player's level. Each listed gold list (gold only, no other
	// item) gets a fixed range: its average over a whole game (at the survey levels) times `rarity`,
	// spread by ± `spread`.
	struct Rank
	{
		bool                     enabled{ true };
		double                   rarity{ 0.7 };
		double                   spread{ 0.6 };
		std::vector<std::string> lists;
	};
	Rank rank;

	// Ghosts carry no purse: when a ghost dies, the gold it inherited (often from bandit templates)
	// is removed before its remains are searched.
	struct Ghosts
	{
		bool                     enabled{ true };
		std::vector<std::string> keywords{ "ActorTypeGhost" };  // on the actor or its race
		bool                     ghostFlag{ true };              // the actor's "Is Ghost" flag also counts
		std::vector<std::string> exclude;                        // actor bases that keep their gold
	};
	Ghosts ghosts;

	// Skeletons met outdoors carry no purse either: bones that walk out of the ground have no use for
	// coins. In tombs and ruins (interiors) their gold is left to TombLoot.
	struct Skeletons
	{
		bool                     enabled{ true };
		std::vector<std::string> races{ "skeleton" };  // a race whose EditorID contains one of these (any case)
		bool                     outdoorsOnly{ true };  // false: in interiors too
		std::vector<std::string> exclude;               // actor bases that keep their gold
	};
	Skeletons skeletons;

	Survey                     survey{ Survey::kSummary };
	std::vector<std::uint16_t> surveyLevels{ 1, 10, 20, 30, 50 };  // player levels at which expected gold is computed

	// Reads the file; on a missing or invalid file, keeps the defaults and says so.
	static Config Load();
};
