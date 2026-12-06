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
#include "../app/pch.h"
#include <winrt/Microsoft.UI.Xaml.Automation.Peers.h>
#include "../app/pdf/session.h"
#include "../app/App.xaml.h"
#include "../app/SettingsWindow.h"
#include "../app/MusicPane.h"
#include "../app/NightRunPane.h"
#include "../app/StampImage.h"
#include "../app/helpers/version.h"
#include "../app/helpers/logging.h"
#include "../app/helpers/filter.h"
#include "../app/MainWindow.xaml.h"
#include "../app/pdf/engine.h"
#include "../app/pdf/printing.h"
#include "../app/printing/controller.h"
#include "surface_test.h"
#include "music_capture.h"
#include "pdf_test_files.h"

#include <chrono>
#include <fstream>
#include <functional>
#include <future>
#include <iterator>
#include <memory>
#include <microsoft.ui.xaml.window.h>
#include <PrintManagerInterop.h>
#include <stdexcept>
#include <string_view>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Microsoft.UI.Xaml.Automation.h>
#include <winrt/Microsoft.UI.Xaml.Automation.Peers.h>
#include <winrt/Microsoft.UI.Xaml.Automation.Provider.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;

namespace winrt::Sable::implementation {
// Windows keeps windows started by a background launcher out of the
// foreground, and the keyboard probes need it. Joining the foreground
// thread's input queue for one call lets the probe window take it. A
// window that can't be joined (another session's, or a higher integrity
// level's, like a system error box) refuses that; then one zero-distance
// mouse move makes this process the one with the last input, which
// Windows also lets take the foreground.
inline bool bringToFront(HWND window) {
	const auto foreground = GetForegroundWindow();
	const auto mine = GetCurrentThreadId();
	const auto theirs =
	    foreground ? GetWindowThreadProcessId(foreground, nullptr) : 0;
	const bool joined =
	    theirs && theirs != mine && AttachThreadInput(mine, theirs, TRUE);
	BringWindowToTop(window);
	SetForegroundWindow(window);
	if (joined) {
		AttachThreadInput(mine, theirs, FALSE);
	}
	if (GetForegroundWindow() != window) {
		INPUT nudge{};
		nudge.type = INPUT_MOUSE;
		nudge.mi.dwFlags = MOUSEEVENTF_MOVE;
		SendInput(1, &nudge, sizeof(nudge));
		SetForegroundWindow(window);
	}
	return GetForegroundWindow() == window;
}

// the window holding the foreground, for a probe that couldn't take it
inline std::string foregroundOwner() {
	const auto foreground = GetForegroundWindow();
	if (!foreground) {
		return "no window";
	}
	char name[256]{};
	GetClassNameA(foreground, name, static_cast<int>(std::size(name)));
	DWORD process = 0;
	GetWindowThreadProcessId(foreground, &process);
	std::string image = "a process Sable can't open";
	if (const auto handle =
	        OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process)) {
		wchar_t path[MAX_PATH]{};
		DWORD size = MAX_PATH;
		if (QueryFullProcessImageNameW(handle, 0, path, &size)) {
			const std::wstring_view full(path, size);
			image = to_string(full.substr(full.find_last_of(L'\\') + 1));
		}
		CloseHandle(handle);
	}
	return std::string(name) + " window of " + image + " (process " +
	       std::to_string(process) + ")";
}

struct TabsTest {
	weak_ref<MainWindow> window;
	pdf::Engine& engine;
	App& app;
	TextBlock status;
	Border report;
	Microsoft::UI::Dispatching::DispatcherQueueTimer timer{nullptr};
	bool shortcuts = false;
	bool settingsOnly = false;
	bool windowsOnly = false;
	int settingsCapturePhase = -1;
	// General is captured twice, the second time with Custom's sliders
	bool settingsCaptureCustom = false;
	std::filesystem::path settingsCaptureDirectory;
	SIZE settingsCaptureSize{};
	std::optional<helpers::NightPDFSettings> settingsCaptureSnapshot;
	bool filtersOnly = false;
	bool propertiesOnly = false;
	bool panOnly = false;
	bool gesturesOnly = false;
	bool longGesturesOnly = false;
	Windows::Foundation::Point gesturePoint{};
	int gestureRound = 0;
	int freezeShows = 0;
	helpers::PageSize gestureSize{};
	bool layoutOnly = false;
	bool panelsOnly = false;
	bool motionOnly = false;
	int motionIntermediate = 0;
	int motionViews = 0;
	double motionOffset = 0;
	ScrollViewer::ViewChanged_revoker motionViewChanged;
	// 20 opens and closes of one element, timing the frames as they go
	int motionCycles = 0;
	// the first frame after each change (layout and all) with animations
	// off and on, and the worst frame after it while something moves
	double motionChangeOff = 0, motionChangeOn = 0, motionMoving = 0;
	double motionAfterOff = 0;
	int motionFrame = 0;
	std::chrono::steady_clock::time_point motionLastFrame{};
	std::chrono::steady_clock::time_point motionToggledAt{};
	Media::CompositionTarget::Rendering_revoker motionRendering;
	std::vector<std::chrono::steady_clock::time_point> musicClosings;
	bool musicClosingWatch = false;
	void motionWatchFrames();
	bool motionCycle(const std::function<void(bool)>& toggle);
	int panelsRound = 0;
	std::vector<std::string> panelsSeen;
	std::vector<std::string> panelsFaults;
	ViewerPage* panelsShort = nullptr;
	bool presentationOnly = false;
	bool saveCopyOnly = false;
	bool keyboardOnly = false;
	bool keyboardInputOnly = false;
	HWND inputWindow = nullptr;
	double inputZoom = 0;
	hstring inputText;
	std::size_t inputMatch = 0;
	int layoutRound = 0;
	double layoutZoom = 0;
	pdf::PageKey layoutKey{};
	double panX = 0, panY = 0;
	std::uint64_t propertiesRequest = 0;
	bool linksOnly = false;
	bool printOnly = false;
	std::shared_ptr<printing::Controller> printPreviewController;
	bool finishOnly = false;
	bool editOnly = false;
	bool musicOnly = false;
	bool selectionOnly = false;
	bool rotationOnly = false;
	bool redrawOnly = false;
	winrt::com_ptr<ID2D1Device> redrawDevice;
	int rotationRound = 0;
	helpers::PageSize rotationSize{};
	bool findOnly = false;
	bool outlineOnly = false;
	bool highlightOnly = false;
	bool annotationActionsOnly = false;
	int annotationMenus = 0;
	ListViewItem annotationRow{nullptr};
	std::optional<pdf::Annotation> annotationSnapshot;
	pdf::TextMarkup selectionMarkup = pdf::TextMarkup::Highlight;
	std::string markupSubtype = "Highlight";
	bool noteEditOnly = false;
	bool checkBoxOnly = false;
	bool radioOnly = false;
	bool choiceOnly = false, choiceList = false;
	bool mixedFormOnly = false;
	bool passwordFormOnly = false;
	bool multilineOnly = false;
	bool combOnly = false;
	bool inheritedOnly = false;
	bool inheritedCheckBoxOnly = false;
	bool noSpellCheckOnly = false;
	bool sortedChoiceOnly = false;
	bool clearListOnly = false, defaultListOnly = false;
	int boundedTextStage = 0;
	int inheritedCheckBoxStage = 0;
	int defaultListStage = 0;
	std::uint64_t mixedRevision = 0;
	std::filesystem::path buttonFieldPath;
	bool markupCommentOnly = false;
	bool notePlacementOnly = false;
	bool ellipsePlacementOnly = false;
	bool inkDrawingOnly = false;
	bool stampOnly = false;
	bool inkEditOnly = false;
	bool stampEditOnly = false;
	bool lineArrowOnly = false;
	bool textBoxUnicodeOnly = false;
	float stampEditWidth = 0;
	bool fillMarksOnly = false;
	bool organizeOnly = false;
	bool combineOnly = false;
	int combineHomeStep = 0;
	bool exportOnly = false;
	bool readAloudOnly = false;
	bool toolSurfacesOnly = false;
	bool accessibilityOnly = false;
	int findings = 0;
	Microsoft::UI::Xaml::Automation::Peers::AutomationPeer pagePeer{nullptr};
	Windows::Foundation::IAsyncAction stampFixtures{nullptr};
	std::filesystem::path stampPath;
	bool notesOnly = false;
	bool notesRefusalTried = false;
	Windows::Foundation::IAsyncOperation<bool> notesSave{nullptr};
	std::filesystem::path notesPath;
	std::shared_ptr<std::promise<void>> notesGate;
	com_ptr<ID2D1Bitmap1> notesOldRaster;
	bool notesFailedReplacement = false;
	static Windows::Foundation::IAsyncOperation<ContentDialogResult>
	notesChoice(ContentDialogResult choice) {
		co_return choice;
	}
	bool commentsOnly = false;
	bool commentLocationsOnly = false;
	bool commentFactorStarted = false, commentFactorSeen = false;
	bool commentFactorCorrect = false;
	ScrollViewer::ViewChanged_revoker commentFactorChanged;
	std::uint64_t commentVersion = 0;
	bool attachmentsOnly = false;
	bool attachmentSaveOnly = false;
	std::filesystem::path attachmentTarget;
	std::shared_ptr<winrt::handle> attachmentGate;
	hstring attachmentName;
	int attachmentPicks = 0;
	static Windows::Foundation::IAsyncOperation<hstring>
	attachmentChoice(hstring path, std::shared_ptr<winrt::handle> gate) {
		if (gate) {
			co_await resume_on_signal(gate->get());
		}
		co_return path;
	}
	static Windows::Foundation::IAsyncOperation<
	    Windows::Foundation::Collections::IVectorView<hstring>>
	documentChoice(std::vector<hstring> paths, bool fail = false) {
		if (fail) {
			throw hresult_error(E_FAIL);
		}
		co_return single_threaded_vector<hstring>(std::move(paths)).GetView();
	}
	ListViewItem attachmentItem{nullptr};
	std::size_t outlinePage = 0;
	std::string copiedText;
	int copyCalls = 0;
	int musicSeeks = 0;
	music::Snapshot musicSnapshot;
	Windows::Foundation::IAsyncOperation<Windows::Storage::Streams::IBuffer>
	    musicArt{nullptr};
	std::weak_ptr<music::Session> closedMusic;
	int editCopies = 0;
	int editCuts = 0;
	int step = 0;
	int ticks = 0;
	// set while a tick runs. Starting XAudio2 for Night Run's first sound
	// waits on another apartment, and that wait lets the timer fire again
	// inside the running step.
	bool ticking = false;
	int dragStarts = 0;
	int dragFinishes = 0;
	int dragResult = 0;
	using DropView = Windows::ApplicationModel::DataTransfer::DataPackageView;
	Windows::Foundation::IAsyncOperation<DropView> dropSetup{nullptr};
	DropView dropData{nullptr};
	com_ptr<MainWindow> closedDropWindow;
	com_ptr<MainWindow> sizingWindow;
	com_ptr<MainWindow> peerWindow;
	std::filesystem::path settingsPath;
	std::unique_ptr<helpers::SettingsStore> uiStore;
	// the scratch start-preset.json tabsTest points Settings at
	std::filesystem::path startPresetPath;
	double peerZoom = 0;

	static Windows::Foundation::IAsyncOperation<DropView> makeDropData() {
		using namespace Windows::Storage;
		const auto pages = co_await StorageFile::GetFileFromPathAsync(
		    std::filesystem::absolute(L"tests/fixtures/pages.pdf").wstring());
		const auto invalid = co_await StorageFile::GetFileFromPathAsync(
		    std::filesystem::absolute(L"tests/fixtures/not_pdf.pdf").wstring());
		Windows::ApplicationModel::DataTransfer::DataPackage data;
		data.SetStorageItems(std::vector<IStorageItem>{pages, pages, invalid});
		co_return data.GetView();
	}

	double zoom = 0;
	bool positioned = false;
	com_ptr<ViewerPage> first;

	TabsTest(MainWindow& owner, pdf::Engine& pdf, App& application)
	    : window(owner.get_weak()), engine(pdf), app(application) {
		settingsPath =
		    std::filesystem::temp_directory_path() /
		    ("sable_settings_ui_" + std::to_string(GetCurrentProcessId()) +
		     "_" +
		     std::to_string(
		         std::chrono::steady_clock::now().time_since_epoch().count()) +
		     ".json");
		uiStore = std::make_unique<helpers::SettingsStore>(
		    settingsPath, helpers::versionString());
	}
	~TabsTest() {
		std::error_code ignored;
		std::filesystem::remove(settingsPath, ignored);
		if (!startPresetPath.empty()) {
			std::filesystem::remove(startPresetPath, ignored);
		}
		if (!attachmentTarget.empty()) {
			std::filesystem::remove(attachmentTarget, ignored);
		}
	}

	void focus(bool pageBox) {
		if (auto owner = window.get()) {
			if (auto current = owner->Viewer()) {
				auto v = get_self<ViewerPage>(current);
				if (pageBox) {
					v->PageBox().Focus(FocusState::Programmatic);
				} else {
					v->Scroller().Focus(FocusState::Programmatic);
				}
			}
		}
	}
	void clearBindings() {
		if (auto owner = window.get()) {
			owner->m_shortcuts.clear();
			if (auto tab = owner->Tabs().SelectedItem().try_as<TabViewItem>()) {
				tab.Focus(FocusState::Programmatic);
			}
		}
	}
	void check(bool condition,
	           const std::string& message = "tab check failed") {
		if (!condition) {
			throw std::runtime_error(message);
		}
	}
	bool ready(ViewerPage& viewer) {
		return viewer.m_layout && !viewer.m_startPage && !viewer.m_settling &&
		       !viewer.m_landingAt;
	}
	void settingsCaptureTick(MainWindow& owner);
	void keybindSettings(SettingsWindow& settings);
	void propertiesTick(MainWindow& owner);
	void filterValues(MainWindow& owner, const helpers::SliderValues& expected);
	void filterTick(MainWindow& owner);
	void linkTick(MainWindow& owner);
	void printTick(MainWindow& owner);
	void openNightRun(MainWindow& owner);
	void checkNightRunKeys(MainWindow& owner);
	void closeNightRun(MainWindow& owner);
	void finishTick(MainWindow& owner);
	static Windows::Foundation::IAsyncOperation<
	    Windows::Storage::Streams::IBuffer>
	makeMusicArtwork(int kind = 0) {
		using namespace Windows::Graphics::Imaging;
		Windows::Storage::Streams::InMemoryRandomAccessStream stream;
		const auto encoder = co_await BitmapEncoder::CreateAsync(
		    BitmapEncoder::PngEncoderId(), stream);
		std::vector<std::uint8_t> pixels(96 * 96 * 4);
		for (int y = 0; y < 96; ++y) {
			for (int x = 0; x < 96; ++x) {
				const auto at = static_cast<std::size_t>((y * 96 + x) * 4);
				const bool circle =
				    (x - 48) * (x - 48) + (y - 48) * (y - 48) < 700;
				pixels[at] = kind == 0   ? 0
				             : kind == 1 ? (circle ? 60 : 140)
				                         : (circle ? 70 : 25);
				pixels[at + 1] = kind == 0   ? 0
				                 : kind == 1 ? (circle ? 180 : 225)
				                             : (circle ? 42 : 15);
				pixels[at + 2] = kind == 0   ? 255
				                 : kind == 1 ? 255
				                             : (circle ? 28 : 8);
				pixels[at + 3] = 255;
			}
		}
		encoder.SetPixelData(BitmapPixelFormat::Bgra8,
		                     BitmapAlphaMode::Straight, 96, 96, 96, 96, pixels);
		co_await encoder.FlushAsync();
		stream.Seek(0);
		Windows::Storage::Streams::DataReader reader(stream);
		const auto size = static_cast<std::uint32_t>(stream.Size());
		co_await reader.LoadAsync(size);
		co_return reader.ReadBuffer(size);
	}
	void musicTick(MainWindow& owner);
	void editTick(MainWindow& owner);

	void
	deliverKeys(std::initializer_list<std::pair<unsigned, unsigned>> chords);

	void keyboardInputTick(MainWindow& owner);

	void redrawTick(MainWindow& owner);

	void keyboardTick(MainWindow& owner);

	void saveCopyTick(MainWindow& owner);

	void attachmentSaveTick(MainWindow& owner);

	void commentLocationsTick(MainWindow& owner);
	void annotationActionsTick(MainWindow& owner);
	void highlightTick(MainWindow& owner);
	void passwordFormTick(MainWindow& owner);
	void mixedFormTick(MainWindow& owner);

	void choiceFieldTick(MainWindow& owner);
	void buttonFieldTick(MainWindow& owner);
	void noteEditTick(MainWindow& owner);
	static Windows::Foundation::IAsyncAction
	makeStampFixtures(std::filesystem::path png) {
		const auto store =
		    [](const std::filesystem::path& path,
		       const Windows::Storage::Streams::IBuffer& encoded) {
			    std::vector<std::uint8_t> pixels(encoded.Length());
			    Windows::Storage::Streams::DataReader::FromBuffer(encoded)
			        .ReadBytes(pixels);
			    std::ofstream out(path, std::ios::binary | std::ios::trunc);
			    out.write(reinterpret_cast<const char*>(pixels.data()),
			              static_cast<std::streamsize>(pixels.size()));
			    check_bool(static_cast<bool>(out));
		    };
		const auto artwork = co_await makeMusicArtwork();
		store(png, artwork);
		store(png.parent_path() / L"wrong.jpg", artwork);
		using namespace Windows::Graphics::Imaging;
		using namespace Windows::Storage::Streams;
		InMemoryRandomAccessStream stream;
		const auto encoder = co_await BitmapEncoder::CreateAsync(
		    BitmapEncoder::JpegEncoderId(), stream);
		std::vector<std::uint8_t> pixels(16 * 8 * 4, 255);
		encoder.SetPixelData(BitmapPixelFormat::Bgra8, BitmapAlphaMode::Ignore,
		                     16, 8, 96, 96, pixels);
		co_await encoder.FlushAsync();
		stream.Seek(0);
		DataReader reader(stream);
		const auto size = static_cast<std::uint32_t>(stream.Size());
		co_await reader.LoadAsync(size);
		const auto jpg = png.parent_path() / L"stamp.jpg";
		store(jpg, reader.ReadBuffer(size));
		const auto decoded = std::make_shared<pdf::StampImage>();
		co_await decodeStampImage(hstring(jpg.wstring()), decoded);
		check_bool(decoded->valid() && decoded->width == 16 &&
		           decoded->height == 8);
	}
	void fillMarksTick(MainWindow& owner);
	void stampTick(MainWindow& owner);
	void inkDrawingTick(MainWindow& owner);
	void inkEditTick(MainWindow& owner);
	void stampEditTick(MainWindow& owner);
	void lineArrowTick(MainWindow& owner);
	void textBoxUnicodeTick(MainWindow& owner);
	void notePlacementTick(MainWindow& owner);
	void notesTick(MainWindow& owner);
	void commentsTick(MainWindow& owner);
	void attachmentsTick(MainWindow& owner);
	void outlineTick(MainWindow& owner);
	void findTick(MainWindow& owner);
	void selectionTick(MainWindow& owner);
	void presentationTick(MainWindow& owner);
	void layoutTick(MainWindow& owner);
	void panelsTick(MainWindow& owner);
	void motionTick(MainWindow& owner);
	void longGesturesTick(MainWindow& owner);
	void gesturesTick(MainWindow& owner);
	void panTick(MainWindow& owner);
	void rotationTick(MainWindow& owner);
	void organizeTick(MainWindow& owner);
	void combineTick(MainWindow& owner);
	void exportTick(MainWindow& owner);
	void readAloudTick(MainWindow& owner);
	void toolSurfacesTick(MainWindow& owner);
	void accessibilityTick(MainWindow& owner);
	int auditSurface(const UIElement& root, const std::wstring& surface,
	                 bool walkTabs);
	void tick();
};
} // namespace winrt::Sable::implementation
