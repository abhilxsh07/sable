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
#include "helpers/start_preset.h"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

using helpers::SliderValues;
using helpers::StartPreset;

namespace {
std::filesystem::path scratch(const std::string& name) {
	const auto dir =
	    std::filesystem::temp_directory_path() /
	    ("sable-start-preset-" + name + "-" +
	     std::to_string(::testing::UnitTest::GetInstance()->random_seed()));
	std::filesystem::create_directories(dir);
	return dir;
}

void write(const std::filesystem::path& file, const char* text) {
	std::ofstream out(file, std::ios::binary | std::ios::trunc);
	out << text;
}

std::string read(const std::filesystem::path& file) {
	std::ifstream in(file, std::ios::binary);
	std::ostringstream text;
	text << in.rdbuf();
	return text.str();
}

TEST(StartPreset, DefaultsWithoutAFile) {
	const auto start = helpers::loadStartPreset({});
	EXPECT_EQ(start.preset, "default");
	EXPECT_EQ(start.custom, (SliderValues{0, 0, 0, 0, 0, 0}));
	// the window's own starting values, NightPDF's Default
	EXPECT_EQ(helpers::startValues(start), SliderValues{});
	EXPECT_FALSE(helpers::saveStartPreset({}, start));
	const auto dir = scratch("missing");
	EXPECT_EQ(helpers::loadStartPreset(dir / "start-preset.json"),
	          StartPreset{});
	std::error_code ignored;
	std::filesystem::remove_all(dir, ignored);
}

TEST(StartPreset, EveryPresetRoundTrips) {
	const auto dir = scratch("round-trip");
	const auto file = dir / "start-preset.json";
	for (const auto name : helpers::START_PRESETS) {
		StartPreset start;
		start.preset = std::string(name);
		start.custom = {12, 34, 56, 78, 290, -15.5};
		ASSERT_TRUE(helpers::saveStartPreset(file, start)) << name;
		EXPECT_EQ(helpers::loadStartPreset(file), start) << name;
	}
	// the preset comes first, so the file reads well by hand
	const auto text = read(file);
	const auto custom = text.find("\"custom\": {");
	ASSERT_NE(custom, std::string::npos) << text;
	EXPECT_LT(text.find("\"preset\": \"custom\""), custom) << text;
	std::error_code ignored;
	std::filesystem::remove_all(dir, ignored);
}

TEST(StartPreset, StartValuesFollowThePreset) {
	StartPreset start;
	start.custom = {1, 2, 3, 4, 5, 6};
	const struct {
		const char* preset;
		SliderValues values;
	} cases[] = {{"default", {7, 95, 95, 55, 180, 0}},
	             {"sepia", {0, 0, 25, 100, 0, -30}},
	             {"redeye", {8, 100, 92, 100, 295, -6}},
	             {"original", {0, 0, 0, 0, 0, 0}},
	             {"custom", {1, 2, 3, 4, 5, 6}},
	             // not one of the five, so Default and not upstream's
	             // darkness 9
	             {"nightly", {7, 95, 95, 55, 180, 0}}};
	for (const auto& item : cases) {
		start.preset = item.preset;
		EXPECT_EQ(helpers::startValues(start), item.values) << item.preset;
	}
}

TEST(StartPreset, BadFilesFallBack) {
	const auto dir = scratch("bad");
	const auto file = dir / "start-preset.json";
	for (const char* text :
	     {"not json", "[1, 2]", "null", R"({"preset": 3, "custom": [1]})",
	      R"({"preset": "nightly", "custom": "dark"})",
	      R"({"preset": "Sepia"})"}) {
		write(file, text);
		EXPECT_EQ(helpers::loadStartPreset(file), StartPreset{}) << text;
	}
	// a value the slider can't show is 0, the rest are kept
	write(file, R"({"preset": "custom", "custom": {"brightness": 40,
        "grayness": "95", "inversion": 101, "sepia": -1, "hue": 360,
        "extraBrightness": -100}})");
	auto start = helpers::loadStartPreset(file);
	EXPECT_EQ(start.preset, "custom");
	EXPECT_EQ(start.custom, (SliderValues{40, 0, 0, 0, 360, -100}));
	write(file, R"({"preset": "redeye", "custom": {"hue": 720}})");
	start = helpers::loadStartPreset(file);
	EXPECT_EQ(start.preset, "redeye");
	EXPECT_EQ(start.custom, (SliderValues{0, 0, 0, 0, 0, 0}));
	// an unknown preset isn't written over a good file
	StartPreset odd;
	odd.preset = "nightly";
	EXPECT_FALSE(helpers::saveStartPreset(file, odd));
	EXPECT_EQ(helpers::loadStartPreset(file).preset, "redeye");
	std::error_code ignored;
	std::filesystem::remove_all(dir, ignored);
}
} // namespace
