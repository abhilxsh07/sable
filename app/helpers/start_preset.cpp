/*
Sable, a native port of NightPDF
Copyright (C) 2021  Advaith Madhukar
Copyright (C) 2026  Abhilash Kar

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; version 2
of the License.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
*/
#include "start_preset.h"

#include "store_file.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace helpers {
namespace {
// upstream's slider variables, the names SliderValues uses too, in the
// order of SLIDERS
struct Field {
	const char* key;
	double SliderValues::* value;
};
constexpr Field FIELDS[] = {
    {"brightness", &SliderValues::brightness},
    {"grayness", &SliderValues::grayness},
    {"inversion", &SliderValues::inversion},
    {"sepia", &SliderValues::sepia},
    {"hue", &SliderValues::hue},
    {"extraBrightness", &SliderValues::extraBrightness}};
static_assert(std::size(FIELDS) == SLIDERS.size());
} // namespace

bool isStartPreset(std::string_view preset) {
	return std::find(std::begin(START_PRESETS), std::end(START_PRESETS),
	                 preset) != std::end(START_PRESETS);
}

StartPreset loadStartPreset(const std::filesystem::path& file) noexcept {
	StartPreset start;
	if (file.empty()) {
		return start;
	}
	try {
		const auto text = readStoreFile(file);
		if (!text) {
			return start;
		}
		const auto json = nlohmann::json::parse(*text, nullptr, false);
		if (!json.is_object()) {
			return start;
		}
		if (const auto preset = json.find("preset");
		    preset != json.end() && preset->is_string() &&
		    isStartPreset(preset->get_ref<const std::string&>())) {
			start.preset = preset->get<std::string>();
		}
		const auto custom = json.find("custom");
		if (custom == json.end() || !custom->is_object()) {
			return start;
		}
		for (std::size_t i = 0; i < SLIDERS.size(); ++i) {
			const auto value = custom->find(FIELDS[i].key);
			if (value == custom->end() || !value->is_number()) {
				continue;
			}
			// a hand-edited 1e9 would blow the filter out, so anything the
			// slider can't show stays at 0
			const double number = value->get<double>();
			if (std::isfinite(number) && number >= SLIDERS[i].min &&
			    number <= SLIDERS[i].max) {
				start.custom.*FIELDS[i].value = number;
			}
		}
	} catch (...) {
		return {};
	}
	return start;
}

bool saveStartPreset(const std::filesystem::path& file,
                     const StartPreset& start) noexcept {
	if (file.empty() || !isStartPreset(start.preset)) {
		return false;
	}
	try {
		// ordered, so the file reads the preset first
		nlohmann::ordered_json custom = nlohmann::ordered_json::object();
		for (const auto& field : FIELDS) {
			custom[field.key] = start.custom.*field.value;
		}
		const nlohmann::ordered_json json{{"preset", start.preset},
		                                  {"custom", custom}};
		return withStoreLock(file, [&] {
			return writeStoreFile(file, json.dump(1, '\t') + "\n");
		});
	} catch (...) {
		return false;
	}
}

SliderValues startValues(const StartPreset& start) {
	if (start.preset == "custom") {
		return start.custom;
	}
	// handlePresetChange knows the other four; anything else is Default
	SliderValues values;
	handlePresetChange(isStartPreset(start.preset) ? start.preset : "default",
	                   values);
	return values;
}
} // namespace helpers
