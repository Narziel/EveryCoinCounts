// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#pragma once

// Gold in leveled lists, following the engine's rules. Results are cached: call Reset after any
// change to the lists.
namespace Gold
{
	// Gold001, or nullptr before data load.
	RE::TESForm* Coin();

	// Does this form give gold, directly or through its sub-lists?
	bool Reaches(const RE::TESForm* a_form);

	// Average gold one roll of this form gives at a player level.
	double Expected(const RE::TESForm* a_form, std::uint16_t a_level);

	void Reset();
}
