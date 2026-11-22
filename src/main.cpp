// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#include "Beasts.h"
#include "Config.h"
#include "Ghosts.h"
#include "Rank.h"
#include "Survey.h"

namespace
{
	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		if (a_msg->type != SKSE::MessagingInterface::kDataLoaded) {
			return;
		}
		const auto config = Config::Load();
		{
			const auto start = std::chrono::steady_clock::now();
			Beasts::Apply(config);
			Rank::Apply(config);
			Ghosts::Install(config);
			const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
			logger::info("[Startup] Beasts, rank and ghosts: {} ms", ms);
		}
		if (config.survey != Config::Survey::kOff) {  // after the changes: the survey shows what the game will give
			const auto start = std::chrono::steady_clock::now();
			Survey::Run(config);
			const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
			logger::info("[Startup] Survey: {} ms", ms);
		}
	}
}

SKSE_PLUGIN_LOAD(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse, { .logLevel = spdlog::level::info });

	logger::info("Loading {} v{} (runtime {})", SKSE::GetPluginName(), SKSE::GetPluginVersion(), REL::Module::get().version());

	if (!SKSE::GetMessagingInterface()->RegisterListener(OnMessage)) {
		logger::error("Cannot listen to SKSE messages");
		return false;
	}

	logger::info("Plugin loaded");
	return true;
}
