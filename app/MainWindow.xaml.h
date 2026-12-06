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

#include "MainWindow.g.h"
#include <functional>
#include "HomePage.xaml.h"
#include "ViewerPage.xaml.h"
#include "helpers/keybinds.h"
#include "helpers/settings.h"
#include "helpers/start_preset.h"

#include <filesystem>
#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <chrono>
#include <vector>
#include <winrt/Microsoft.UI.Windowing.h>
#include <winrt/Microsoft.UI.Xaml.Input.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>

struct SettingsWindow;

namespace music {
class Pane;
}

namespace night_run {
class Pane;
}

namespace winrt::Sable::implementation {
struct MainWindow : MainWindowT<MainWindow> {
	MainWindow();
	explicit MainWindow(helpers::NightPDFSettings settings);
	void InitializeComponent();
	static std::filesystem::path settingsPath();
	void setSettingsStore(helpers::SettingsStore& store) {
		m_settingsStore = &store;
	}
	void
	onDocumentProperties(const winrt::Windows::Foundation::IInspectable&,
	                     const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onOpenSettings(const winrt::Windows::Foundation::IInspectable&,
	                    const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onPrint(const winrt::Windows::Foundation::IInspectable&,
	             const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onSaveCopy(const winrt::Windows::Foundation::IInspectable&,
	                const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onEditCommand(const winrt::Windows::Foundation::IInspectable& sender,
	                   const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);

	void setEngine(pdf::Engine& engine) {
		m_engine = &engine;
	}

	// adds a document tab, or selects the one already open for this path
	void openDocument(pdf::Engine& engine, const std::filesystem::path& path,
	                  std::optional<int> page,
	                  std::vector<std::filesystem::path> combine = {});

	void onToggleFullScreen(const winrt::Windows::Foundation::IInspectable&,
	                        const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onMinimize(const winrt::Windows::Foundation::IInspectable&,
	                const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onOpenLink(const winrt::Windows::Foundation::IInspectable& sender,
	                const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onNavSelectionChanged(
	    const winrt::Microsoft::UI::Xaml::Controls::NavigationView&,
	    const winrt::Microsoft::UI::Xaml::Controls::
	        NavigationViewSelectionChangedEventArgs& args);
	void onPresetClick(const winrt::Windows::Foundation::IInspectable& sender,
	                   const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onResetZoom(const winrt::Windows::Foundation::IInspectable&,
	                 const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onZoomIn(const winrt::Windows::Foundation::IInspectable&,
	              const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onZoomOut(const winrt::Windows::Foundation::IInspectable&,
	               const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void updateCursorToolMenu();
	void updateLayoutMenu();
	void onClickSpreads(const winrt::Windows::Foundation::IInspectable&,
	                    const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onPageLayout(const winrt::Windows::Foundation::IInspectable&,
	                  const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onCursorTool(const winrt::Windows::Foundation::IInspectable&,
	                  const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onRotateView(const winrt::Windows::Foundation::IInspectable&,
	                  const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onPresentation(const winrt::Windows::Foundation::IInspectable&,
	                    const winrt::Microsoft::UI::Xaml::RoutedEventArgs&);
	void onHideConfigurator(
	    const winrt::Windows::Foundation::IInspectable&,
	    const winrt::Microsoft::UI::Xaml::Input::TappedRoutedEventArgs&);
	void onKeepConfigurator(
	    const winrt::Windows::Foundation::IInspectable&,
	    const winrt::Microsoft::UI::Xaml::Input::TappedRoutedEventArgs& args);
	void onFilterKeyDown(
	    const winrt::Windows::Foundation::IInspectable&,
	    const winrt::Microsoft::UI::Xaml::Input::KeyRoutedEventArgs& args);
	void showShellError(const winrt::hstring& title,
	                    const winrt::hstring& message) noexcept;

  private:
#ifdef SABLE_SURFACE_TEST
	friend struct TabsTest;
	std::function<void(std::wstring_view)> m_shellFault;
#endif
	struct DocumentTab {
		std::filesystem::path path;
		winrt::Microsoft::UI::Xaml::Controls::TabViewItem tab;
		winrt::Sable::ViewerPage viewer;
		std::optional<int> page;
		bool opened = false;
	};
	winrt::Sable::ViewerPage Viewer();
	winrt::fire_and_forget pickDocuments();
	winrt::fire_and_forget saveCopy();
	// MainUpdateCheck.cpp
	winrt::fire_and_forget checkForUpdates();
	void showUpdate(const winrt::hstring& tag, const winrt::hstring& page);
	std::shared_ptr<std::atomic_bool> m_saveCopyCancel;
	winrt::weak_ref<winrt::Sable::ViewerPage> m_saveCopyViewer;
#ifdef SABLE_SURFACE_TEST
	std::function<winrt::Windows::Foundation::IAsyncOperation<winrt::hstring>(
	    winrt::hstring)>
	    m_copyPicker;
#endif
	winrt::fire_and_forget dropDocuments(
	    winrt::Windows::ApplicationModel::DataTransfer::DataPackageView data);
	void openDroppedFiles(const std::vector<std::filesystem::path>& files);
	void setupOpen();
	void setupEdit();
	void setupMusic();
	std::shared_ptr<music::Pane> m_music;
	void beginEditMenu();
	void endEditMenu();
	void commitMenuEdit();
	void updateEditMenu();
	winrt::Microsoft::UI::Xaml::Controls::TextBox editTarget();
	winrt::weak_ref<winrt::Microsoft::UI::Xaml::Controls::TextBox> m_editTarget;
	winrt::weak_ref<winrt::Sable::ViewerPage> m_editViewer;
	winrt::weak_ref<winrt::Sable::ViewerPage> m_editPdf;
	unsigned m_editGeneration = 0;
	bool m_editClosing = false;
	int m_editSelectionStart = 0;
	int m_editSelectionLength = 0;
	void selectTab();
	winrt::fire_and_forget
	closeTab(winrt::Microsoft::UI::Xaml::Controls::TabViewItem tab);
	void removeTab(winrt::Microsoft::UI::Xaml::Controls::TabViewItem tab);
	winrt::fire_and_forget closeWithNotes();
	winrt::Windows::Foundation::IAsyncOperation<bool>
	saveNotes(winrt::Sable::ViewerPage document);
	winrt::Windows::Foundation::IAsyncOperation<bool>
	confirmNotes(winrt::Sable::ViewerPage document);
	bool m_closePending = false, m_allowNoteClose = false,
	     m_notesSaving = false;
#ifdef SABLE_SURFACE_TEST
	std::function<winrt::Windows::Foundation::IAsyncOperation<winrt::hstring>(
	    winrt::hstring)>
	    m_notesPicker;
	std::function<winrt::Windows::Foundation::IAsyncOperation<
	    winrt::Windows::Foundation::Collections::IVectorView<winrt::hstring>>()>
	    m_documentPicker;
	std::function<winrt::Windows::Foundation::IAsyncOperation<
	    winrt::Microsoft::UI::Xaml::Controls::ContentDialogResult>()>
	    m_notesChoice;
#endif
	void keepFocus();
	void reopenTab();
	void openTool(std::wstring_view tool);
	void viewerCommand(std::wstring_view command);
	winrt::fire_and_forget combinePdfs();
	winrt::fire_and_forget
	saveCombined(std::vector<std::filesystem::path> files,
	             winrt::hstring name = L"Combined.pdf");
	bool m_combining = false;
	void selectTabPosition(int index);
	void moveTab(int index);
	void beginTabDrag();
	void endTabDrag();
	void updateTabWidths();
	winrt::Windows::Foundation::IInspectable m_dragSelection{nullptr};
	std::vector<DocumentTab> m_tabs;
	std::vector<std::filesystem::path> m_closedTabs;
	pdf::Engine* m_engine = nullptr;
	bool m_closing = false;
	bool m_picking = false;
	// the tool the next picked PDF opens in, when Home asked for one.
	std::wstring m_toolNext;
	bool m_printing = false;
	// the Shift+Alt+M alerts on screen, oldest first
	struct Morty {
		winrt::Microsoft::UI::Xaml::Controls::InfoBar alert{nullptr};
		std::chrono::steady_clock::time_point fadeAt;
		winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer timer{nullptr};
		bool fading = false;
	};
	std::vector<Morty> m_morties;
	void showMorty();
	void onMortyTick(winrt::Microsoft::UI::Xaml::Controls::InfoBar alert);
	void removeMorty(winrt::Microsoft::UI::Xaml::Controls::InfoBar alert);
	std::shared_ptr<night_run::Pane> m_nightRun;
	winrt::Microsoft::UI::Xaml::Controls::TabViewItem m_nightRunTab{nullptr};
	void openNightRun();
	bool nightRunSelected();
	bool m_movingTab = false;
	void setupWindow();
	void setupTitleBar();
	bool routeKey(unsigned key, unsigned modifiers, bool repeated = false);
	void setupPresentation();
	bool presentationKey(unsigned key, unsigned modifiers, bool repeated);
	void endPresentation(bool restorePresenter = true);
	winrt::Sable::ViewerPage m_presentationViewer{nullptr};
	winrt::Microsoft::UI::Windowing::AppWindowPresenter m_beforePresentation{
	    nullptr};
	void setupTabKeys();
	void rebuildShortcuts();
	void dispatchShortcut(const helpers::Shortcut& shortcut);
	std::vector<helpers::Shortcut> m_shortcuts;
	helpers::KeybindsMap m_shortcutBindings;
	const helpers::NightPDFSettings m_settings;
	helpers::SettingsStore* m_settingsStore = nullptr;
	std::shared_ptr<::SettingsWindow> m_settingsWindow;
	void updateTitleBar();
	void syncTitleBar();
	void setupSliders();
	void refreshSliders();
	void paintPresetChips();
	void setPreset(const std::string& preset);
	void followStartPreset();
	void updateFilter();
	void toggleConfigurator();
	void alignConfigurator();
	helpers::SliderValues m_values;
	std::string m_preset = "default";
	// the reading mode from Settings this window last took
	helpers::StartPreset m_start;
	bool m_settingSliders = false;
	bool m_compactTitle = false;
	winrt::Microsoft::UI::Xaml::Controls::IconSource m_titleIcon{nullptr};
	std::vector<winrt::Microsoft::UI::Xaml::Controls::Slider> m_sliders;
	std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_sliderLabels;

	// kept around so leaving full screen gets the same window back, minimum
	// size and all
	winrt::Microsoft::UI::Windowing::OverlappedPresenter m_presenter{nullptr};
};
} // namespace winrt::Sable::implementation

namespace winrt::Sable::factory_implementation {
struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow> {};
} // namespace winrt::Sable::factory_implementation
