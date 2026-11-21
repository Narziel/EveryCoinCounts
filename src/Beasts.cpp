// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#include "Beasts.h"

#include "Forms.h"
#include "Gold.h"

namespace Beasts
{
	namespace
	{
		constexpr std::uint16_t kRefLevel = 20;  // level of the averages in the log

		std::vector<RE::BGSKeyword*> Keywords(const std::vector<std::string>& a_edids)
		{
			std::vector<RE::BGSKeyword*> out;
			for (const auto& edid : a_edids) {
				RE::BGSKeyword* found = nullptr;
				for (auto* kw : RE::TESDataHandler::GetSingleton()->GetFormArray<RE::BGSKeyword>()) {
					const char* name = kw ? kw->GetFormEditorID() : nullptr;
					if (name && edid == name) {
						found = kw;
						break;
					}
				}
				if (found) {
					out.push_back(found);
				} else {
					logger::warn("[Beasts] keyword {} not found, skipped", edid);
				}
			}
			return out;
		}

		std::unordered_set<const RE::TESForm*> Forms(const std::vector<std::string>& a_refs, const char* a_what)
		{
			std::unordered_set<const RE::TESForm*> out;
			for (const auto& ref : a_refs) {
				if (auto* form = Forms::Resolve(ref)) {
					out.insert(form);
				} else {
					logger::info("[Beasts] {} {} not loaded, skipped", a_what, ref);
				}
			}
			return out;
		}

		RE::TESLevItem* Make()
		{
			auto* factory = RE::IFormFactory::GetConcreteFormFactoryByType<RE::TESLevItem>();
			return factory ? factory->Create() : nullptr;
		}

		RE::TESLevItem*                                           empty = nullptr;   // gives nothing
		std::unordered_map<const RE::TESLevItem*, RE::TESLevItem*> copies;           // sub-list -> its copy without gold
		std::unordered_set<const RE::TESForm*>                    keepLists;

		// The form that replaces a_form in a stripped list: the empty list for gold, a copy without
		// gold for a sub-list that gives some, a_form itself otherwise.
		RE::TESForm* Stripped(RE::TESForm* a_form, std::uint32_t a_depth = 0);

		RE::TESLevItem* Copy(const RE::TESLevItem* a_list, std::uint32_t a_depth)
		{
			if (auto it = copies.find(a_list); it != copies.end()) {
				return it->second;
			}
			auto* copy = Make();
			if (!copy) {
				return nullptr;
			}
			copies[a_list] = copy;  // before the entries: a loop ends on the copy itself
			copy->entries.resize(a_list->entries.size());
			for (std::uint32_t i = 0; i < a_list->entries.size(); ++i) {
				copy->entries[i] = a_list->entries[i];
				copy->entries[i].form = Stripped(a_list->entries[i].form, a_depth + 1);
			}
			copy->numEntries = static_cast<std::uint8_t>(copy->entries.size());
			copy->chanceNone = a_list->chanceNone;
			copy->llFlags = a_list->llFlags;
			copy->chanceGlobal = a_list->chanceGlobal;
			return copy;
		}

		RE::TESForm* Stripped(RE::TESForm* a_form, std::uint32_t a_depth)
		{
			if (!a_form) {
				return a_form;
			}
			if (a_form == Gold::Coin()) {
				return empty;
			}
			auto* list = a_form->As<RE::TESLevItem>();
			if (!list || a_depth > 32 || keepLists.contains(a_form) || !Gold::Reaches(a_form)) {
				return a_form;
			}
			auto* copy = Copy(list, a_depth);
			return copy ? copy : a_form;
		}

		struct Users
		{
			std::uint32_t            creatures{ 0 };
			std::uint32_t            others{ 0 };
			std::vector<std::string> creatureExamples;
			std::vector<std::string> otherExamples;
		};

		std::string Who(const RE::TESNPC* a_npc)
		{
			const char* name = a_npc->GetName();
			return std::format("{} \"{}\" ({})", Forms::Label(a_npc), name ? name : "", a_npc->race ? Forms::Label(a_npc->race) : "no race"s);
		}

		std::string Join(const std::vector<std::string>& a_list)
		{
			std::string out;
			for (const auto& s : a_list) {
				out += out.empty() ? s : " ; " + s;
			}
			return out;
		}
	}

	void Apply(const Config& a_config)
	{
		const auto& cfg = a_config.beasts;
		if (!cfg.enabled) {
			logger::info("[Beasts] off");
			return;
		}
		const auto creatureKws = Keywords(cfg.creatureKeywords);
		const auto keepKws = Keywords(cfg.keepKeywords);
		const auto include = Forms(cfg.include, "included death item");
		const auto exclude = Forms(cfg.exclude, "excluded death item");
		keepLists = Forms(cfg.keepLists, "kept list");

		// Who carries each death item that gives gold. A creature: its race has a creature keyword
		// and no kept keyword, and its look does not come from a template (such an NPC has a stand-in
		// race: city guards are foxes).
		std::map<RE::TESLevItem*, Users> users;
		for (auto* npc : RE::TESDataHandler::GetSingleton()->GetFormArray<RE::TESNPC>()) {
			if (!npc || !npc->deathItem || !Gold::Reaches(npc->deathItem)) {
				continue;
			}
			const auto* race = npc->race;
			const bool  templated = npc->UsesTemplate() && npc->actorData.templateUseFlags.any(RE::ACTOR_BASE_DATA::TEMPLATE_USE_FLAG::kTraits);
			const bool  creature = race && !templated && std::ranges::any_of(creatureKws, [&](auto* kw) { return race->HasKeyword(kw); }) &&
			                      std::ranges::none_of(keepKws, [&](auto* kw) { return race->HasKeyword(kw); });
			auto& u = users[npc->deathItem];
			if (creature) {
				++u.creatures;
				if (u.creatureExamples.size() < 3) {
					u.creatureExamples.push_back(Who(npc));
				}
			} else {
				++u.others;
				if (u.otherExamples.size() < 3) {
					u.otherExamples.push_back(Who(npc));
				}
			}
		}

		if (!empty) {
			empty = Make();
			if (!empty) {
				logger::error("[Beasts] leveled list factory failed: nothing changed");
				return;
			}
			empty->chanceNone = 100;
		}

		std::uint32_t stripped = 0;
		std::uint32_t npcs = 0;
		for (auto& [item, u] : users) {
			const bool forced = include.contains(item);
			if (exclude.contains(item)) {
				logger::info("[Beasts] kept {} (excluded in the config): {} creatures, {} others", Forms::Label(item), u.creatures, u.others);
				continue;
			}
			if (!forced && (u.creatures == 0 || u.others > 0)) {
				if (u.creatures > 0) {
					logger::info("[Beasts] kept {}: shared by {} creatures and {} others (e.g. {})", Forms::Label(item), u.creatures, u.others,
						Join(u.otherExamples));
				}
				continue;
			}
			const double before = Gold::Expected(item, kRefLevel);
			std::uint32_t changed = 0;
			for (auto& entry : item->entries) {
				auto* replaced = Stripped(entry.form);
				if (replaced != entry.form) {
					entry.form = replaced;
					++changed;
				}
			}
			Gold::Reset();
			++stripped;
			npcs += u.creatures + u.others;
			logger::info("[Beasts] {} (winner {}){}: {} entries without gold, gold {:.2f} -> {:.2f} at level {}; {} creatures (e.g. {})",
				Forms::Label(item), Forms::Winner(item), forced ? " [included]" : "", changed, before, Gold::Expected(item, kRefLevel), kRefLevel,
				u.creatures + u.others, Join(u.creatureExamples.empty() ? u.otherExamples : u.creatureExamples));
		}
		logger::info("[Beasts] {} death items without gold, carried by {} NPC records; {} sub-lists copied without gold", stripped, npcs,
			copies.size());
	}
}
