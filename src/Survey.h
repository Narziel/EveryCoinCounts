// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#pragma once

#include "Config.h"

// Survey of gold as the game really sees it, after every plugin: which leveled lists give gold and
// how much on average at several player levels, which races carry it (inventory and death item),
// and which lists bring it into chests and NPC inventories. Log only: nothing is changed.
namespace Survey
{
	void Run(const Config& a_config);
}
