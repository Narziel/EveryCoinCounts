// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#include "Config.h"

namespace
{
	const std::filesystem::path kFile{ "Data/SKSE/Plugins/EveryCoinCounts/EveryCoinCounts.json" };
}

Config Config::Load()
{
	Config        cfg;
	std::ifstream file(kFile);
	if (!file) {
		logger::warn("[Config] {} not found: defaults kept", kFile.string());
		return cfg;
	}
	try {
		const auto json = nlohmann::json::parse(file, nullptr, true, true);  // comments allowed
		if (auto it = json.find("survey"); it != json.end() && it->is_string()) {
			const auto mode = it->get<std::string>();
			cfg.survey = mode == "off" ? Survey::kOff : mode == "summary" ? Survey::kSummary : Survey::kFull;
		}
		if (auto it = json.find("survey_levels"); it != json.end() && it->is_array()) {
			std::vector<std::uint16_t> levels;
			for (const auto& v : *it) {
				if (v.is_number_integer()) {
					levels.push_back(static_cast<std::uint16_t>(std::clamp(v.get<int>(), 1, 255)));
				}
			}
			if (!levels.empty()) {
				std::ranges::sort(levels);
				cfg.surveyLevels = std::move(levels);
			}
		}
	} catch (const std::exception& e) {
		logger::error("[Config] {} is invalid ({}): defaults kept", kFile.string(), e.what());
		return Config{};
	}
	constexpr const char* kSurveyNames[] = { "off", "summary", "full" };
	std::string           levels;
	for (auto l : cfg.surveyLevels) {
		levels += std::format("{}{}", levels.empty() ? "" : ", ", l);
	}
	logger::info("[Config] read: survey {}, levels {}", kSurveyNames[static_cast<int>(cfg.survey)], levels);
	return cfg;
}
