// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#include "Ghosts.h"

#include "Forms.h"
#include "Gold.h"

namespace Ghosts
{
	void InstallGhosts(const Config& a_config);
	void InstallSkeletons(const Config& a_config);

	namespace
	{
		std::vector<RE::BGSKeyword*>           keywords;    // a ghost has one of these (actor or race)…
		bool                                   ghostFlag{ true };  // …or the "Is Ghost" flag
		std::unordered_set<const RE::TESForm*> exclude;     // actor bases that keep their gold
		bool                                   ghostsOn{ false };

		// Skeletons met outdoors (config "skeletons").
		bool                                   skeletonsOn{ false };
		std::unordered_set<const RE::TESRace*> skeletonRaces;
		bool                                   outdoorsOnly{ true };
		std::unordered_set<const RE::TESForm*> skeletonExclude;

		bool Excluded(RE::Actor* a_actor, const std::unordered_set<const RE::TESForm*>& a_set)
		{
			const auto* base = a_actor->GetActorBase();
			return base && (a_set.contains(base) || a_set.contains(base->GetRootFaceNPC()));
		}

		bool IsOutdoorSkeleton(RE::Actor* a_actor)
		{
			if (!skeletonsOn || !skeletonRaces.contains(a_actor->GetRace())) {
				return false;
			}
			if (outdoorsOnly) {
				const auto* cell = a_actor->GetParentCell();
				if (!cell || cell->IsInteriorCell()) {
					return false;
				}
			}
			return !Excluded(a_actor, skeletonExclude);
		}

		bool IsGhost(RE::Actor* a_actor)
		{
			if (ghostFlag && a_actor->IsGhost()) {
				return true;
			}
			return std::ranges::any_of(keywords, [&](auto* kw) { return a_actor->HasKeyword(kw); });
		}

		void StripGold(RE::ActorHandle a_handle, const char* a_tag)
		{
			const auto actor = a_handle.get();
			auto*      coin = Gold::Coin();
			if (!actor || !coin) {
				return;
			}
			const auto counts = actor->GetInventoryCounts([&](RE::TESBoundObject& a_obj) { return &a_obj == coin; });
			std::int32_t total = 0;
			for (const auto& [obj, count] : counts) {
				total += count;
			}
			if (total <= 0) {
				return;
			}
			actor->RemoveItem(coin->As<RE::TESBoundObject>(), total, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
			logger::info("[{}] {} ({}): {} gold removed", a_tag, Forms::Named(actor->GetActorBase()), Forms::Label(actor.get()), total);
		}

		class DeathSink final : public RE::BSTEventSink<RE::TESDeathEvent>
		{
		public:
			static DeathSink* Get()
			{
				static DeathSink sink;
				return &sink;
			}

			RE::BSEventNotifyControl ProcessEvent(const RE::TESDeathEvent* a_event, RE::BSTEventSource<RE::TESDeathEvent>*) override
			{
				// Fast path: only the "dead" event of an actor that is a ghost, or a skeleton outdoors.
				if (!a_event || !a_event->dead || !a_event->actorDying) {
					return RE::BSEventNotifyControl::kContinue;
				}
				auto* actor = a_event->actorDying->As<RE::Actor>();
				if (!actor || actor == RE::PlayerCharacter::GetSingleton()) {
					return RE::BSEventNotifyControl::kContinue;
				}
				const char* tag = nullptr;
				if (ghostsOn && IsGhost(actor) && !Excluded(actor, exclude)) {
					tag = "Ghosts";
				} else if (IsOutdoorSkeleton(actor)) {
					tag = "Skeletons";
				} else {
					return RE::BSEventNotifyControl::kContinue;
				}
				// Death items are in the inventory by now; the removal itself waits for the next task
				// so the engine has finished with the death.
				SKSE::GetTaskInterface()->AddTask([handle = actor->GetHandle(), tag]() { StripGold(handle, tag); });
				return RE::BSEventNotifyControl::kContinue;
			}
		};
	}

	void Install(const Config& a_config)
	{
		InstallGhosts(a_config);
		InstallSkeletons(a_config);
		if (ghostsOn || skeletonsOn) {
			RE::ScriptEventSourceHolder::GetSingleton()->AddEventSink<RE::TESDeathEvent>(DeathSink::Get());
		}
	}

	void InstallSkeletons(const Config& a_config)
	{
		const auto& cfg = a_config.skeletons;
		if (!cfg.enabled || cfg.races.empty()) {
			logger::info("[Skeletons] off");
			return;
		}
		std::vector<std::string> parts;
		for (const auto& r : cfg.races) {
			std::string low(r);
			std::ranges::transform(low, low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			parts.push_back(std::move(low));
		}
		std::string names;
		for (auto* race : RE::TESDataHandler::GetSingleton()->GetFormArray<RE::TESRace>()) {
			const char* edid = race ? race->GetFormEditorID() : nullptr;
			if (!edid || !*edid) {
				continue;
			}
			std::string low(edid);
			std::ranges::transform(low, low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if (std::ranges::any_of(parts, [&](const auto& p) { return low.find(p) != std::string::npos; })) {
				skeletonRaces.insert(race);
				names += std::format("{}{}", names.empty() ? "" : ", ", edid);
			}
		}
		for (const auto& ref : cfg.exclude) {
			if (auto* form = Forms::Resolve(ref)) {
				skeletonExclude.insert(form);
			} else {
				logger::warn("[Skeletons] exclude {} not found, skipped", ref);
			}
		}
		outdoorsOnly = cfg.outdoorsOnly;
		if (skeletonRaces.empty()) {
			logger::warn("[Skeletons] no race matches, off");
			return;
		}
		skeletonsOn = true;
		logger::info("[Skeletons] on{}: {} races ({}), {} excluded", outdoorsOnly ? " outdoors" : "", skeletonRaces.size(), names, skeletonExclude.size());
	}

	void InstallGhosts(const Config& a_config)
	{
		const auto& cfg = a_config.ghosts;
		if (!cfg.enabled) {
			logger::info("[Ghosts] off");
			return;
		}
		for (const auto& edid : cfg.keywords) {
			RE::BGSKeyword* found = nullptr;
			for (auto* kw : RE::TESDataHandler::GetSingleton()->GetFormArray<RE::BGSKeyword>()) {
				const char* name = kw ? kw->GetFormEditorID() : nullptr;
				if (name && edid == name) {
					found = kw;
					break;
				}
			}
			if (found) {
				keywords.push_back(found);
			} else {
				logger::warn("[Ghosts] keyword {} not found, skipped", edid);
			}
		}
		ghostFlag = cfg.ghostFlag;
		for (const auto& ref : cfg.exclude) {
			if (auto* form = Forms::Resolve(ref)) {
				exclude.insert(form);
			} else {
				logger::warn("[Ghosts] exclude {} not found, skipped", ref);
			}
		}
		if (keywords.empty() && !ghostFlag) {
			logger::warn("[Ghosts] no keyword and no ghost flag: nothing to detect, off");
			return;
		}
		ghostsOn = true;
		logger::info("[Ghosts] on: {} keywords, ghost flag {}, {} excluded", keywords.size(), ghostFlag ? "on" : "off", exclude.size());
	}
}
