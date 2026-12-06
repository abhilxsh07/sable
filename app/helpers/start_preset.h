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
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "sliders.h"

namespace helpers {
// The preset a new window starts in, picked under Settings > General.
// NightPDF always started on Default. This lives in start-preset.json next
// to config.json, like update-check.json, so config.json keeps NightPDF's
// keys.
struct StartPreset {
	// default, sepia, redeye, original or custom
	std::string preset = "default";
	// where Custom starts. NightPDF's Custom always started from "original"
	// (no filter), so that's what these are until someone moves them.
	SliderValues custom{0, 0, 0, 0, 0, 0};

	bool operator==(const StartPreset&) const = default;
};

// the five presets in the order Settings lists them
inline constexpr std::string_view START_PRESETS[] = {
    "default", "sepia", "redeye", "original", "custom"};

bool isStartPreset(std::string_view preset);

// A missing or unreadable file gives the defaults. A preset that isn't one
// of the five is Default, and a Custom value that isn't a number inside its
// slider's range is 0.
StartPreset loadStartPreset(const std::filesystem::path& file) noexcept;
bool saveStartPreset(const std::filesystem::path& file,
                     const StartPreset& start) noexcept;

// the slider values a window starting with start shows
SliderValues startValues(const StartPreset& start);
} // namespace helpers
