// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#pragma once

#include "Config.h"

// Block A: beasts carry no purse. A death item given only to creatures (by the keywords of their
// race) loses its gold; everything else in it stays. Gold coming straight from the death item, or
// from one of its sub-lists, is replaced by an empty list (the sub-list by a copy without gold,
// made at launch: the original is shared with the rest of the world). Creature inventories, where
// mod authors put a boss's treasure, are never touched.
namespace Beasts
{
	void Apply(const Config& a_config);
}
