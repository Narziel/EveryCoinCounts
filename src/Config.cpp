// SPDX-License-Identifier: GPL-3.0-or-later
// Every Coin Counts — Copyright (C) 2026 narziel. See COPYING.

#include "Config.h"

namespace
{
	const std::filesystem::path kFile{ "Data/SKSE/Plugins/EveryCoinCounts/EveryCoinCounts.json" };

	// The array at a_key, or a_default when the key is missing.
	std::vector<std::string> Strings(const nlohmann::json& a_json, const char* a_key, std::vector<std::string> a_default = {})
	{
		auto it = a_json.find(a_key);
		if (it == a_json.end() || !it->is_array()) {
			return a_default;
		}
		std::vector<std::string> out;
		for (const auto& v : *it) {
			if (v.is_string()) {
				out.push_back(v.get<std::string>());
			}
		}
		return out;
	}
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
			cfg.survey = mode == "off" ? Survey::kOff : mode == "full" ? Survey::kFull : Survey::kSummary;
		}
		if (auto it = json.find("beasts"); it != json.end() && it->is_object()) {
			auto& b = cfg.beasts;
			b.enabled = it->value("enabled", true);
			b.creatureKeywords = Strings(*it, "creature_keywords", b.creatureKeywords);
			b.keepKeywords = Strings(*it, "keep_keywords", b.keepKeywords);
			b.include = Strings(*it, "include");
			b.exclude = Strings(*it, "exclude");
			b.keepLists = Strings(*it, "keep_lists");
		}
		if (auto it = json.find("rank"); it != json.end() && it->is_object()) {
			auto& r = cfg.rank;
			r.enabled = it->value("enabled", true);
			r.rarity = std::clamp(it->value("rarity", 0.7), 0.0, 5.0);
			r.spread = std::clamp(it->value("spread", 0.6), 0.0, 1.0);
			r.lists = Strings(*it, "lists");
		}
		if (auto it = json.find("ghosts"); it != json.end() && it->is_object()) {
			auto& g = cfg.ghosts;
			g.enabled = it->value("enabled", true);
			g.keywords = Strings(*it, "keywords", g.keywords);
			g.ghostFlag = it->value("ghost_flag", true);
			g.exclude = Strings(*it, "exclude");
		}
		if (auto it = json.find("skeletons"); it != json.end() && it->is_object()) {
			auto& s = cfg.skeletons;
			s.enabled = it->value("enabled", true);
			s.races = Strings(*it, "races", s.races);
			s.outdoorsOnly = it->value("outdoors_only", true);
			s.exclude = Strings(*it, "exclude");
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
	logger::info("[Config] read: survey {}, levels {}; beasts {} ({} included, {} excluded, {} kept lists); rank {} ({} lists, rarity {}, spread {})",
		kSurveyNames[static_cast<int>(cfg.survey)], levels, cfg.beasts.enabled ? "on" : "off", cfg.beasts.include.size(),
		cfg.beasts.exclude.size(), cfg.beasts.keepLists.size(), cfg.rank.enabled ? "on" : "off", cfg.rank.lists.size(), cfg.rank.rarity,
		cfg.rank.spread);
	return cfg;
}
