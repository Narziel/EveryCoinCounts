// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#include "Survey.h"

#include "Forms.h"

namespace Survey
{
	namespace
	{
		constexpr RE::FormID kGoldID = 0x0000000F;  // Gold001
		RE::TESForm*         gold = nullptr;

		// "EditorID Plugin|0xID" when powerofthree's Tweaks keeps editor IDs, else the label alone.
		std::string Name(const RE::TESForm* a_form)
		{
			const char* edid = a_form ? a_form->GetFormEditorID() : nullptr;
			return edid && *edid ? std::format("{} {}", edid, Forms::Label(a_form)) : Forms::Label(a_form);
		}

		// Does this form give gold, directly or through its sub-lists?
		std::unordered_map<const RE::TESForm*, bool> reaches;
		bool ReachesGold(const RE::TESForm* a_form, std::uint32_t a_depth = 0)
		{
			if (!a_form) {
				return false;
			}
			if (a_form == gold) {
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
				if (ReachesGold(e.form, a_depth + 1)) {
					found = true;
					break;
				}
			}
			reaches[a_form] = found;
			return found;
		}

		// Average gold one roll of a form gives at a player level, following the engine's rules for
		// leveled lists: entries at or below the level; all of them ("use all"), one among all of
		// them ("from all levels"), or one among those at the highest level; then the chance none.
		std::map<std::pair<const RE::TESForm*, std::uint16_t>, double> memo;
		double Expected(const RE::TESForm* a_form, std::uint16_t a_level, std::uint32_t a_depth = 0)
		{
			if (!a_form) {
				return 0.0;
			}
			if (a_form == gold) {
				return 1.0;
			}
			auto* list = const_cast<RE::TESLevItem*>(a_form->As<RE::TESLevItem>());
			if (!list || a_depth > 32 || !ReachesGold(a_form)) {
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
				sum += e->count * Expected(e->form, a_level, a_depth + 1);
			}
			double value = useAll || eligible.empty() ? sum : sum / static_cast<double>(eligible.size());
			const double none = list->chanceGlobal ? list->chanceGlobal->value : static_cast<double>(list->chanceNone);
			value *= 1.0 - std::clamp(none, 0.0, 100.0) / 100.0;
			memo[key] = value;
			return value;
		}

		std::string Values(const RE::TESForm* a_form, std::int32_t a_count, const std::vector<std::uint16_t>& a_levels)
		{
			std::string out;
			for (auto l : a_levels) {
				out += std::format("{}{:.0f}@{}", out.empty() ? "" : " ", a_count * Expected(a_form, l), l);
			}
			return out;
		}

		std::string Keywords(const RE::BGSKeywordForm* a_form, std::string_view a_prefix)
		{
			std::string out;
			if (!a_form) {
				return out;
			}
			for (std::uint32_t i = 0; i < a_form->numKeywords; ++i) {
				const char* edid = a_form->keywords[i] ? a_form->keywords[i]->GetFormEditorID() : nullptr;
				if (edid && std::string_view{ edid }.starts_with(a_prefix)) {
					out += out.empty() ? edid : ","s + edid;
				}
			}
			return out;
		}

		// A gold source and who uses it: chests, or NPCs (inventory or death item).
		struct Source
		{
			const RE::TESForm*       form{ nullptr };
			std::int32_t             count{ 1 };
			std::uint32_t            users{ 0 };
			std::vector<std::string> examples;

			void Add(const RE::TESForm* a_user)
			{
				++users;
				if (examples.size() < 5) {
					examples.push_back(Name(a_user));
				}
			}
		};
		using Sources = std::map<std::pair<const RE::TESForm*, std::int32_t>, Source>;

		void Print(const char* a_tag, Sources& a_sources, std::uint16_t a_ref, const std::vector<std::uint16_t>& a_levels, std::size_t a_max)
		{
			std::vector<Source*> sorted;
			for (auto& [key, s] : a_sources) {
				sorted.push_back(&s);
			}
			std::ranges::sort(sorted, [&](auto* a, auto* b) {
				return a->users * a->count * Expected(a->form, a_ref) > b->users * b->count * Expected(b->form, a_ref);
			});
			std::size_t shown = 0;
			for (auto* s : sorted) {
				if (shown++ >= a_max) {
					logger::info("[{}] … {} more sources", a_tag, sorted.size() - a_max);
					break;
				}
				std::string ex;
				for (const auto& e : s->examples) {
					ex += ex.empty() ? e : " ; "s + e;
				}
				logger::info("[{}] {} x{}: {} users, gold {} (e.g. {})", a_tag, Name(s->form), s->count, s->users, Values(s->form, s->count, a_levels), ex);
			}
		}
	}

	void Run(const Config& a_config)
	{
		gold = RE::TESForm::LookupByID(kGoldID);
		if (!gold) {
			logger::error("[Survey] Gold001 not found: survey skipped");
			return;
		}
		reaches.clear();
		memo.clear();
		const auto& levels = a_config.surveyLevels;
		const auto  ref = levels[levels.size() / 2];  // reference level for sorting (20 by default)
		const bool  full = a_config.survey == Config::Survey::kFull;
		auto*       dh = RE::TESDataHandler::GetSingleton();

		// 1. Gold lists.
		std::vector<RE::TESLevItem*> lists;
		std::uint32_t                direct = 0;
		for (auto* lvli : dh->GetFormArray<RE::TESLevItem>()) {
			if (lvli && ReachesGold(lvli)) {
				lists.push_back(lvli);
				if (std::ranges::any_of(lvli->entries, [](const auto& e) { return e.form == gold; })) {
					++direct;
				}
			}
		}
		logger::info("[Lists] {} leveled lists give gold ({} directly); gold per roll at levels {}", lists.size(), direct,
			Values(gold, 1, levels));
		if (full) {
			std::ranges::sort(lists, [&](auto* a, auto* b) { return Expected(a, ref) > Expected(b, ref); });
			for (auto* l : lists) {
				logger::info("[Lists] {} (winner {}): flags {}, none {}%{}, {} entries, gold {}", Name(l), Forms::Winner(l),
					static_cast<int>(l->llFlags), static_cast<int>(l->chanceNone), l->chanceGlobal ? " (global)" : "", l->entries.size(),
					Values(l, 1, levels));
			}
		}

		// 2. Races: gold carried in inventory and in the death item, by race.
		struct RaceStat
		{
			std::uint32_t npcs{ 0 };
			std::uint32_t withGold{ 0 };
			std::uint32_t templated{ 0 };  // inventory from a template: not counted here
			double        inventory{ 0.0 };
			double        death{ 0.0 };
			std::vector<std::string> examples;  // NPCs with gold in their inventory, and where it comes from
		};
		std::map<const RE::TESRace*, RaceStat> races;
		Sources                                npcSources, deathSources, chestSources;
		for (auto* npc : dh->GetFormArray<RE::TESNPC>()) {
			if (!npc) {
				continue;
			}
			auto& r = races[npc->race];
			++r.npcs;
			if (npc->UsesTemplate() && npc->actorData.templateUseFlags.any(RE::ACTOR_BASE_DATA::TEMPLATE_USE_FLAG::kInventory)) {
				++r.templated;
			}
			double inv = 0.0;
			npc->ForEachContainerObject([&](RE::ContainerObject& a_obj) {
				if (a_obj.obj && ReachesGold(a_obj.obj)) {
					inv += a_obj.count * Expected(a_obj.obj, ref);
					if (r.examples.size() < 4) {
						r.examples.push_back(std::format("{} \"{}\" < {} x{}", Name(npc), npc->GetName(), Name(a_obj.obj), a_obj.count));
					}
					npcSources[{ a_obj.obj, a_obj.count }].form = a_obj.obj;
					npcSources[{ a_obj.obj, a_obj.count }].count = a_obj.count;
					npcSources[{ a_obj.obj, a_obj.count }].Add(npc);
				}
				return RE::BSContainer::ForEachResult::kContinue;
			});
			double death = 0.0;
			if (npc->deathItem && ReachesGold(npc->deathItem)) {
				death = Expected(npc->deathItem, ref);
				auto& s = deathSources[{ npc->deathItem, 1 }];
				s.form = npc->deathItem;
				s.Add(npc);
			}
			r.inventory += inv;
			r.death += death;
			if (inv > 0.0 || death > 0.0 || (npc->deathItem && ReachesGold(npc->deathItem))) {
				++r.withGold;
			}
		}
		std::vector<std::pair<const RE::TESRace*, RaceStat*>> sortedRaces;
		for (auto& [race, stat] : races) {
			if (stat.withGold) {
				sortedRaces.emplace_back(race, &stat);
			}
		}
		std::ranges::sort(sortedRaces, [](auto& a, auto& b) { return a.second->withGold > b.second->withGold; });
		logger::info("[Races] {} races have NPCs that carry gold (average per NPC with gold, at level {})", sortedRaces.size(), ref);
		for (auto& [race, s] : sortedRaces) {
			logger::info("[Races] {} [{}]: {} of {} NPCs carry gold ({} use a template's inventory), inventory {:.1f}, death item {:.1f}",
				Name(race), race ? Keywords(race, "ActorType") : ""s, s->withGold, s->npcs, s->templated, s->inventory / s->withGold,
				s->death / s->withGold);
			for (const auto& e : s->examples) {
				logger::info("[Races]   inventory: {}", e);
			}
		}

		// 3. Chests.
		std::uint32_t chests = 0;
		for (auto* cont : dh->GetFormArray<RE::TESObjectCONT>()) {
			if (!cont) {
				continue;
			}
			bool has = false;
			cont->ForEachContainerObject([&](RE::ContainerObject& a_obj) {
				if (a_obj.obj && ReachesGold(a_obj.obj)) {
					auto& s = chestSources[{ a_obj.obj, a_obj.count }];
					s.form = a_obj.obj;
					s.count = a_obj.count;
					s.Add(cont);
					has = true;
				}
				return RE::BSContainer::ForEachResult::kContinue;
			});
			chests += has;
		}

		const std::size_t max = full ? 400 : 15;
		logger::info("[Chests] {} chests give gold, through {} sources (sorted by total gold at level {})", chests, chestSources.size(), ref);
		Print("Chests", chestSources, ref, levels, max);
		logger::info("[NPCs] {} sources of gold in NPC inventories", npcSources.size());
		Print("NPCs", npcSources, ref, levels, max);
		logger::info("[Death] {} death items give gold", deathSources.size());
		Print("Death", deathSources, ref, levels, max);
	}
}
