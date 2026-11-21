// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#include "Rank.h"

#include "Forms.h"
#include "Gold.h"

namespace Rank
{
	namespace
	{
		constexpr std::uint32_t kAmounts = 5;

		std::string Values(const RE::TESForm* a_form, const std::vector<std::uint16_t>& a_levels)
		{
			std::string out;
			for (auto l : a_levels) {
				out += std::format("{}{:.0f}@{}", out.empty() ? "" : " ", Gold::Expected(a_form, l), l);
			}
			return out;
		}
	}

	void Apply(const Config& a_config)
	{
		const auto& cfg = a_config.rank;
		if (!cfg.enabled) {
			logger::info("[Rank] off");
			return;
		}
		const auto& levels = a_config.surveyLevels;
		auto*       coin = Gold::Coin();
		std::uint32_t done = 0;
		for (const auto& ref : cfg.lists) {
			auto* form = Forms::Resolve(ref);
			auto* list = form ? form->As<RE::TESLevItem>() : nullptr;
			if (!list) {
				logger::info("[Rank] {} not loaded or not a leveled list, skipped", ref);
				continue;
			}
			if (list->entries.empty() || !std::ranges::all_of(list->entries, [&](const auto& e) { return e.form == coin; })) {
				logger::warn("[Rank] {} (winner {}) holds something else than gold: kept as it is", Forms::Label(list), Forms::Winner(list));
				continue;
			}

			// Average over a whole game, as the load order set it.
			double sum = 0.0;
			for (auto l : levels) {
				sum += Gold::Expected(list, l);
			}
			const double average = sum / static_cast<double>(levels.size());
			const auto   before = Values(list, levels);
			const double none = list->chanceGlobal ? list->chanceGlobal->value : static_cast<double>(list->chanceNone);
			const double keep = 1.0 - std::clamp(none, 0.0, 100.0) / 100.0;
			// The amounts are drawn when the list gives something: the chance none stays as it was.
			const double target = keep > 0.0 ? average * cfg.rarity / keep : 0.0;
			const double low = target * (1.0 - cfg.spread);
			const double high = target * (1.0 + cfg.spread);

			list->entries.resize(kAmounts);
			std::string amounts;
			for (std::uint32_t i = 0; i < kAmounts; ++i) {
				const double v = low + (high - low) * i / (kAmounts - 1);
				const auto   count = static_cast<std::uint16_t>(std::clamp(std::lround(v), 1L, 65535L));
				list->entries[i] = { coin, count, 1, 0, nullptr };
				amounts += std::format("{}{}", amounts.empty() ? "" : " ", count);
			}
			list->numEntries = static_cast<std::uint8_t>(kAmounts);
			list->llFlags = RE::TESLeveledList::kCalculateFromAllLevelsLTOrEqPCLevel;  // one amount among all
			Gold::Reset();
			++done;
			logger::info("[Rank] {} (winner {}): {} -> {} (amounts {}; average over a game {:.0f} -> {:.0f})", Forms::Label(list),
				Forms::Winner(list), before, Values(list, levels), amounts, average, average * cfg.rarity);
		}
		logger::info("[Rank] {} gold lists set by rank, rarity {}", done, cfg.rarity);
	}
}
