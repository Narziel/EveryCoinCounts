// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#pragma once

#include "Config.h"

// Ghosts, and skeletons met outdoors, carry no purse. Many ghosts are built on bandit templates and inherit their gold; those
// lists are shared with living bandits, so the gold is taken from the ghost itself when it dies,
// before the player searches its remains. A death listener that returns at once unless the victim
// is a ghost: nothing runs outside deaths.
namespace Ghosts
{
	void Install(const Config& a_config);
}
