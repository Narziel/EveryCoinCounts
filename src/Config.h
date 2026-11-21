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
	Survey                     survey{ Survey::kFull };
	std::vector<std::uint16_t> surveyLevels{ 1, 10, 20, 30, 50 };  // player levels at which expected gold is computed

	// Reads the file; on a missing or invalid file, keeps the defaults and says so.
	static Config Load();
};
