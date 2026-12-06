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

#include "helpers/settings.h"
#include "helpers/start_preset.h"
#include "Appearance.h"
#include <array>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <vector>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

namespace winrt::Sable::implementation {
struct TabsTest;
}

struct SettingsWindow : std::enable_shared_from_this<SettingsWindow> {
	static std::shared_ptr<SettingsWindow>
	open(const winrt::Microsoft::UI::Xaml::Window& owner,
	     helpers::SettingsStore& store, const std::filesystem::path& icon);
	winrt::Microsoft::UI::Xaml::Window window{nullptr};
	// update-check.json; MainWindow sets it next to config.json
	static inline std::filesystem::path s_updateCheckFile;
	// start-preset.json, beside it. MainWindow only fills it in when it's
	// empty, so a probe can point it at a scratch file first.
	static inline std::filesystem::path s_startPresetFile;
	// the reading mode new windows open in. The first window reads it and
	// Settings keeps it current after that, the way config.json gets one
	// store per app.
	static inline std::optional<helpers::StartPreset> s_startPreset;
	// the window Settings was opened from keeps up with the reading mode
	// while it's changed in here
	std::function<void()> m_startPresetChanged;

  private:
#ifdef SABLE_SURFACE_TEST
	friend struct winrt::Sable::implementation::TabsTest;
#endif
	explicit SettingsWindow(helpers::SettingsStore& store) : m_store(store) {}
	void initialize(const winrt::Microsoft::UI::Xaml::Window& owner,
	                const std::filesystem::path& icon);
	void select(const std::string& section);
	void saveTheme();
	void themeChanged();
	appearance::Subscription m_themeChanged;
	winrt::Microsoft::UI::Xaml::Controls::ComboBox m_theme;
	bool m_restoringTheme = false;
	winrt::Microsoft::UI::Xaml::Controls::Grid buildLayout();
	void buildCaptureCard();
	void save(const winrt::Microsoft::UI::Xaml::Controls::CheckBox& box);
	void buildKeybinds();
	void edit(const std::string& action, std::size_t index);
	void dismiss();
	bool capture(unsigned key, bool down, bool repeated = false);
	bool saveBinding(const std::string& action, std::size_t index,
	                 const std::optional<helpers::Keybind>& binding);
	winrt::Microsoft::UI::Xaml::Controls::StackPanel m_keybinds;
	winrt::Microsoft::UI::Xaml::Controls::ScrollViewer m_bindingScroll;
	winrt::Microsoft::UI::Xaml::Controls::Border m_overlay;
	winrt::Microsoft::UI::Xaml::Controls::TextBlock m_captureText;
	winrt::Microsoft::UI::Xaml::Controls::Button m_saveBinding;
	winrt::Microsoft::UI::Xaml::Controls::Button m_cancelBinding;
	winrt::Microsoft::UI::Xaml::Controls::Button m_returnFocus{nullptr};
	helpers::KeybindCapture m_capture;
	std::string m_action;
	std::size_t m_bindingIndex = 0;
	std::array<std::string, 256> m_keyNames;
	helpers::SettingsStore& m_store;
	winrt::Microsoft::UI::Xaml::Controls::TextBlock m_version;
	winrt::Microsoft::UI::Xaml::Controls::TextBlock m_heading, m_description;
	winrt::Microsoft::UI::Xaml::Controls::StackPanel m_about;
	winrt::Microsoft::UI::Xaml::Controls::Expander m_buildDetails;
	winrt::Microsoft::UI::Xaml::Controls::Grid m_shortcuts;
	winrt::Microsoft::UI::Xaml::Controls::ScrollViewer m_detailScroll;
	winrt::Microsoft::UI::Xaml::Controls::StackPanel m_general;
	winrt::Microsoft::UI::Xaml::Controls::InfoBar m_error;
	std::array<winrt::Microsoft::UI::Xaml::Controls::CheckBox, 2> m_checks;
	winrt::Microsoft::UI::Xaml::Controls::CheckBox m_updateCheck;
	void saveUpdateCheck();
	winrt::Microsoft::UI::Xaml::Controls::StackPanel buildStartPreset();
	void showStartPreset();
	void pickStartPreset();
	void moveCustomSlider(std::size_t index, double value);
	void paintStartPreview();
	void saveStartPreset();
	winrt::Microsoft::UI::Xaml::Controls::ComboBox m_startMode;
	winrt::Microsoft::UI::Xaml::Controls::Border m_startPreview;
	winrt::Microsoft::UI::Xaml::Controls::TextBlock m_startSample;
	winrt::Microsoft::UI::Xaml::Controls::StackPanel m_customPanel;
	std::vector<winrt::Microsoft::UI::Xaml::Controls::Slider> m_customSliders;
	std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_customLabels;
	winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_startSave{
	    nullptr};
	// what start-preset.json last had, put back after a failed save
	helpers::StartPreset m_savedStart;
	bool m_restoringStart = false;
	std::vector<winrt::Microsoft::UI::Xaml::Controls::Button> m_sections;
};
