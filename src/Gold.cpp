// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#include "Gold.h"

namespace Gold
{
	namespace
	{
		constexpr RE::FormID kGoldID = 0x0000000F;  // Gold001

		std::unordered_map<const RE::TESForm*, bool>                    reaches;
		std::map<std::pair<const RE::TESForm*, std::uint16_t>, double> memo;

		bool ReachesImpl(const RE::TESForm* a_form, std::uint32_t a_depth)
		{
			if (!a_form) {
				return false;
			}
			if (a_form == Coin()) {
				return true;
			}
			const auto* list = a_form->As<RE::TESLevItem>();
			if (!list || a_depth > 32) {
				return false;
			}
			if (auto it = reaches.find(a_form); it != reaches.end()) {
				return it->second;
			}
			reaches[a_form] = false;  // a loop gives nothing
			bool found = false;
			for (const auto& e : list->entries) {
				if (ReachesImpl(e.form, a_depth + 1)) {
					found = true;
					break;
				}
			}
			reaches[a_form] = found;
			return found;
		}

		// Entries at or below the level; all of them ("use all"), one among all of them ("from all
		// levels"), or one among those at the highest level; then the chance none.
		double ExpectedImpl(const RE::TESForm* a_form, std::uint16_t a_level, std::uint32_t a_depth)
		{
			if (!a_form) {
				return 0.0;
			}
			if (a_form == Coin()) {
				return 1.0;
			}
			const auto* list = a_form->As<RE::TESLevItem>();
			if (!list || a_depth > 32 || !Reaches(a_form)) {
				return 0.0;
			}
			const auto key = std::make_pair(a_form, a_level);
			if (auto it = memo.find(key); it != memo.end()) {
				return it->second;
			}
			memo[key] = 0.0;  // a loop gives nothing

			std::vector<const RE::LEVELED_OBJECT*> eligible;
			std::uint16_t                          top = 0;
			for (const auto& e : list->entries) {
				if (e.level <= a_level) {
					eligible.push_back(&e);
					top = (std::max)(top, e.level);
				}
			}
			const auto flags = list->llFlags;
			const bool useAll = (flags & RE::TESLeveledList::kUseAll) != 0;
			const bool fromAll = (flags & RE::TESLeveledList::kCalculateFromAllLevelsLTOrEqPCLevel) != 0;
			if (!useAll && !fromAll) {
				std::erase_if(eligible, [&](const auto* e) { return e->level != top; });
			}
			double sum = 0.0;
			for (const auto* e : eligible) {
				sum += e->count * ExpectedImpl(e->form, a_level, a_depth + 1);
			}
			double       value = useAll || eligible.empty() ? sum : sum / static_cast<double>(eligible.size());
			const double none = list->chanceGlobal ? list->chanceGlobal->value : static_cast<double>(list->chanceNone);
			value *= 1.0 - std::clamp(none, 0.0, 100.0) / 100.0;
			memo[key] = value;
			return value;
		}
	}

	RE::TESForm* Coin()
	{
		static RE::TESForm* coin = nullptr;
		if (!coin) {
			coin = RE::TESForm::LookupByID(kGoldID);
		}
		return coin;
	}

	bool Reaches(const RE::TESForm* a_form)
	{
		return ReachesImpl(a_form, 0);
	}

	double Expected(const RE::TESForm* a_form, std::uint16_t a_level)
	{
		return ExpectedImpl(a_form, a_level, 0);
	}

	void Reset()
	{
		reaches.clear();
		memo.clear();
	}
}
