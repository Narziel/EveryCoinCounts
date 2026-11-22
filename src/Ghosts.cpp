// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#include "Ghosts.h"

#include "Forms.h"
#include "Gold.h"

namespace Ghosts
{
	namespace
	{
		std::vector<RE::BGSKeyword*>           keywords;    // a ghost has one of these (actor or race)…
		bool                                   ghostFlag{ true };  // …or the "Is Ghost" flag
		std::unordered_set<const RE::TESForm*> exclude;     // actor bases that keep their gold

		bool IsGhost(RE::Actor* a_actor)
		{
			if (ghostFlag && a_actor->IsGhost()) {
				return true;
			}
			return std::ranges::any_of(keywords, [&](auto* kw) { return a_actor->HasKeyword(kw); });
		}

		void StripGold(RE::ActorHandle a_handle)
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
			logger::info("[Ghosts] {} ({}): {} gold removed", Forms::Named(actor->GetActorBase()), Forms::Label(actor.get()), total);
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
				// Fast path: only the "dead" event of an actor that is a ghost.
				if (!a_event || !a_event->dead || !a_event->actorDying) {
					return RE::BSEventNotifyControl::kContinue;
				}
				auto* actor = a_event->actorDying->As<RE::Actor>();
				if (!actor || actor == RE::PlayerCharacter::GetSingleton() ||!IsGhost(actor)) {
					return RE::BSEventNotifyControl::kContinue;
				}
				const auto* base = actor->GetActorBase();
				if (base && (exclude.contains(base) || exclude.contains(base->GetRootFaceNPC()))) {
					return RE::BSEventNotifyControl::kContinue;
				}
				// Death items are in the inventory by now; the removal itself waits for the next task
				// so the engine has finished with the death.
				SKSE::GetTaskInterface()->AddTask([handle = actor->GetHandle()]() { StripGold(handle); });
				return RE::BSEventNotifyControl::kContinue;
			}
		};
	}

	void Install(const Config& a_config)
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
		RE::ScriptEventSourceHolder::GetSingleton()->AddEventSink<RE::TESDeathEvent>(DeathSink::Get());
		logger::info("[Ghosts] on: {} keywords, ghost flag {}, {} excluded", keywords.size(), ghostFlag ? "on" : "off", exclude.size());
	}
}
