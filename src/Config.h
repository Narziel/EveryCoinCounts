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

	Survey                     survey{ Survey::kFull };
	std::vector<std::uint16_t> surveyLevels{ 1, 10, 20, 30, 50 };  // player levels at which expected gold is computed

	// Reads the file; on a missing or invalid file, keeps the defaults and says so.
	static Config Load();
};
