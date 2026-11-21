// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#pragma once

#include "Config.h"

// Block C: gold by rank, not by the player's level. A listed gold list (gold only) is rewritten
// with five amounts, all at level 1, one picked at random: a bandit carries the same purse whether
// the player is level 5 or 50. The new average is the list's own average over a whole game (as the
// load order set it) times the rarity, so a list that a mod made richer stays richer.
namespace Rank
{
	void Apply(const Config& a_config);
}
