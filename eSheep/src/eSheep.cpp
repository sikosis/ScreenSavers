#include "DesktopSnapshot.h"
#include "Landing.h"
#include "SpriteBitmap.h"
#include "Walk.h"

#include <Autolock.h>
#include <Bitmap.h>
#include <Button.h>
#include <CheckBox.h>
#include <Entry.h>
#include <FilePanel.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <Locker.h>
#include <Message.h>
#include <Messenger.h>
#include <OS.h>
#include <Path.h>
#include <ScreenSaver.h>
#include <String.h>
#include <StringView.h>
#include <View.h>

#include <cmath>
#include <memory>
#include <new>
#include <utility>

namespace {

constexpr int kScale = 3;
constexpr int kColumns = 22;
constexpr int kRows = 13;
constexpr int kWidth = kColumns * kScale;
constexpr int kHeight = kRows * kScale;
constexpr char kSpritePath[] = "sprite_path";
constexpr char kCaptureSetting[] = "capture_desktop";
constexpr uint32 kCaptureDesktop = 'esCD';
constexpr uint32 kChoose = 'esCH';
constexpr uint32 kUseBuiltIn = 'esBI';

constexpr char kBody[kRows][kColumns + 1] = {
	".....oo..ooo..........",
	"...oohhoohhvvv........",
	"..ohhhhhwhvlllvo..oo..",
	".oohwhhwwhvlmvvm.oppo.",
	".owwhhhwwwvlmppmoookeo",
	"oowwwwwwwwvllmvvccekko",
	".odwwdwwwwdvmvvccccco.",
	"..oddddddddwwdoccpcco.",
	"...oodddddddoooooo....",
	".....oooooooo.........",
	"......................",
	"......................",
	"......................"
};

struct SpriteSettings {
	BLocker lock;
	BString path;
	bool captureDesktop = false;
};

class SheepConfig : public BView {
public:
	explicit SheepConfig(SpriteSettings& settings)
		: BView("esheep settings", 0), fSettings(settings) {
		fChoose = new BButton("Choose sprite sheet…",
			new BMessage(kChoose));
		fBuiltIn = new BButton("Use built-in sheep", new BMessage(kUseBuiltIn));
		fStatus = new BStringView("sprite status", "Built-in sheep");
		fCapture = new BCheckBox("Show a desktop snapshot",
			new BMessage(kCaptureDesktop));
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_DEFAULT_SPACING)
			.Add(new BStringView("sprite label", "Sheep artwork"))
			.Add(fStatus)
			.Add(fChoose)
			.Add(fBuiltIn)
			.Add(fCapture)
			.Add(new BStringView("capture notice",
				"Open windows may be visible while the saver runs."))
			.AddGlue();
		BAutolock lock(fSettings.lock);
		fCapture->SetValue(fSettings.captureDesktop ? B_CONTROL_ON : B_CONTROL_OFF);
		if (fSettings.path.Length() != 0)
			fStatus->SetText("Custom sprite sheet selected");
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void AttachedToWindow() override {
		fChoose->SetTarget(this);
		fBuiltIn->SetTarget(this);
		fCapture->SetTarget(this);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void MessageReceived(BMessage* message) override {
		switch (message->what) {
			case kCaptureDesktop: {
				BAutolock lock(fSettings.lock);
				fSettings.captureDesktop = fCapture->Value() == B_CONTROL_ON;
				break;
			}
			case kChoose: {
				if (!fPanel) {
					BMessenger target(this);
					fPanel = std::make_unique<BFilePanel>(B_OPEN_PANEL,
						&target, nullptr, B_FILE_NODE, false);
				}
				fPanel->Show();
				break;
			}
			case kUseBuiltIn: {
				BAutolock lock(fSettings.lock);
				fSettings.path.Truncate(0);
				fStatus->SetText("Built-in sheep");
				break;
			}
			case B_REFS_RECEIVED: {
				entry_ref ref;
				BPath path;
				if (message->FindRef("refs", &ref) != B_OK
					|| BEntry(&ref, true).GetPath(&path) != B_OK
					|| !LoadSprites(path.Path())) {
					fStatus->SetText("Invalid walking sprite sheet");
					break;
				}
				BAutolock lock(fSettings.lock);
				fSettings.path = path.Path();
				fStatus->SetText("Custom sprite sheet selected");
				break;
			}
			default:
				BView::MessageReceived(message);
		}
	}
//---------------------------------------------------------------------------------------------------------------------------------//


private:
	SpriteSettings& fSettings;
	BButton* fChoose;
	BButton* fBuiltIn;
	BStringView* fStatus;
	BCheckBox* fCapture;
	std::unique_ptr<BFilePanel> fPanel;
};

class SheepSaver : public BScreenSaver {
public:
	SheepSaver(BMessage* settings, image_id image)
		: BScreenSaver(settings, image) {
		const char* path;
		if (settings && settings->FindString(kSpritePath, &path) == B_OK)
			fSettings.path = path;
		if (settings)
			settings->FindBool(kCaptureSetting, &fSettings.captureDesktop);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void StartConfig(BView* view) override {
		BLayoutBuilder::Group<>(view, B_VERTICAL)
			.Add(new SheepConfig(fSettings));
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	status_t SaveState(BMessage* settings) const override {
		BAutolock lock(fSettings.lock);
		if (!settings)
			return B_BAD_VALUE;
		const status_t status = settings->AddString(kSpritePath, fSettings.path.String());
		return status == B_OK
			? settings->AddBool(kCaptureSetting, fSettings.captureDesktop) : status;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	status_t StartSaver(BView* view, bool preview) override {
		if (!view)
			return B_BAD_VALUE;

		fWalk = {};
		fFirstFrame = true;
		fLoadedPath = "";
		fSprites.reset();
		fDesktop = {};
		fLedges.clear();
		fSceneBounds = BRect();
		bool captureDesktop;
		{
			BAutolock lock(fSettings.lock);
			captureDesktop = fSettings.captureDesktop;
		}
		if (!preview && captureDesktop)
			fDesktop.Capture();
		fNextRefresh = system_time() + kRefreshInterval;
		fRefreshStarted = 0;
		view->SetViewColor(B_TRANSPARENT_COLOR);
		SetTickSize(40000);
		return B_OK;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void StopSaver() override {
		fSprites.reset();
		fDesktop = {};
		fFrame.reset();
		fFrameView = nullptr;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void Draw(BView* view, int32) override {
		if (!view)
			return;

		const BRect bounds = view->Bounds();
		if (!EnsureFrame(bounds) || !fFrame->Lock()) {
			DrawScene(view);
			return;
		}

		DrawScene(fFrameView);
		fFrameView->Sync();
		fFrame->Unlock();
		view->SetDrawingMode(B_OP_COPY);
		view->DrawBitmap(fFrame.get(), fFrame->Bounds(), bounds);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


private:
	bool EnsureFrame(const BRect& bounds) {
		const BRect frameBounds(0, 0, bounds.Width(), bounds.Height());
		if (fFrame && fFrame->Bounds() == frameBounds)
			return true;

		auto frame = std::unique_ptr<BBitmap>(new(std::nothrow)
			BBitmap(frameBounds, B_BITMAP_ACCEPTS_VIEWS, B_RGB32));
		if (!frame || frame->InitCheck() != B_OK || !frame->Lock())
			return false;

		auto* frameView = new(std::nothrow) BView(frameBounds, "eSheep frame",
			B_FOLLOW_NONE, B_WILL_DRAW);
		if (!frameView) {
			frame->Unlock();
			return false;
		}
		frame->AddChild(frameView);
		frameView->SetViewColor(B_TRANSPARENT_COLOR);
		frame->Unlock();
		fFrame = std::move(frame);
		fFrameView = frameView;
		return true;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void DrawScene(BView* view) {
		BString path;
		{
			BAutolock lock(fSettings.lock);
			path = fSettings.path;
		}
		if (path != fLoadedPath) {
			fSprites = LoadSprites(path.String());
			fLoadedPath = path;
		}

		const BRect bounds = view->Bounds();
		const int width = fSprites
			? (fSprites->Bounds().IntegerWidth() + 1) / 4 : kWidth;
		const int height = fSprites ? width : kHeight;
		const int travel = std::max(0, bounds.IntegerWidth() + 1 - width);
		const float floor = bounds.bottom;
		view->SetDrawingMode(B_OP_COPY);
		if (fDesktop.bitmap) {
			const BRect source = fDesktop.bitmap->Bounds();
			view->DrawBitmap(fDesktop.bitmap.get(), source, bounds);
			const bigtime_t now = system_time();
			if (now >= fNextRefresh) {
				fRefreshStarted = now;
				fNextRefresh = now + kRefreshInterval;
				fWalk = {};
				fFirstFrame = true;
			}
			if (fRefreshStarted != 0 && now - fRefreshStarted < kRefreshDuration) {
				const float progress = static_cast<float>(now - fRefreshStarted)
					/ kRefreshDuration;
				const float covered = 1.0f - std::abs(2.0f * progress - 1.0f);
				view->SetHighColor(15, 23, 33);
				view->FillRect(BRect(bounds.left, bounds.top, bounds.right,
					bounds.top + bounds.Height() * covered));
				return;
			}
		} else {
			view->SetHighColor(48, 111, 130);
			view->FillRect(bounds);
		}

		if (fDesktop.bitmap && fSceneBounds != bounds) {
			fSceneBounds = bounds;
			const BRect source = fDesktop.bitmap->Bounds();
			const float scaleX = bounds.Width() / std::max(1.0f, source.Width());
			const float scaleY = bounds.Height() / std::max(1.0f, source.Height());
			fLedges.clear();
			fLedges.reserve(fDesktop.windows.size());
			for (const BRect& frame : fDesktop.windows)
				fLedges.push_back({ bounds.left + frame.left * scaleX,
					bounds.left + frame.right * scaleX,
					bounds.top + frame.top * scaleY });
		}
		const int previousDirection = fWalk.direction;
		const bool resting = !fFirstFrame
			&& fWalk.Rest(fLanding.speed == 0);
		if (!resting)
			fWalk.Step(travel);
		if (fFirstFrame || previousDirection != fWalk.direction) {
			fWalk.x = fWalk.direction > 0 ? travel / 4 : travel * 3 / 4;
			fLanding = { std::min(floor, bounds.top + height), 0 };
			fFirstFrame = false;
		}
		const float x = bounds.left + fWalk.x;
		fLanding.Step(x + width * 0.5f, floor, fLedges);
		const float y = std::max(bounds.top, fLanding.foot - height + 1);

		if (resting) {
			const float labelY = std::max(bounds.top + 12, y - 3);
			view->SetHighColor(44, 36, 65);
			view->DrawString("z z", BPoint(x + width / 2, labelY));
			view->SetHighColor(244, 232, 255);
			view->DrawString("z z", BPoint(x + width / 2 - 1, labelY - 1));
		}

		if (fSprites) {
			const BRect destination(x, y, x + width - 1, y + height - 1);
			BRect source(0, 0, width - 1, height - 1);
			source.OffsetBy(width * (resting ? 0 : fWalk.gait / 2),
				fWalk.direction < 0 ? height : 0);
			view->SetDrawingMode(B_OP_ALPHA);
			view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			view->DrawBitmap(fSprites.get(), source, destination);
			view->SetDrawingMode(B_OP_COPY);
			return;
		}

		for (int row = 0; row < kRows; ++row) {
			for (int column = 0; column < kColumns; ++column) {
				char pixel = kBody[row][column];
				if (pixel == '.')
					continue;
				if (resting && (pixel == 'k' || pixel == 'e'))
					pixel = row == 5 ? 'k' : 'c';
				switch (pixel) {
					case 'h': view->SetHighColor(255, 250, 224); break;
					case 'w': view->SetHighColor(249, 232, 166); break;
					case 'd': view->SetHighColor(191, 172, 120); break;
					case 'c': view->SetHighColor(238, 161, 122); break;
					case 'p': view->SetHighColor(221, 161, 147); break;
					case 'e': view->SetHighColor(255, 253, 245); break;
					case 'k': view->SetHighColor(17, 22, 29); break;
					case 'v': view->SetHighColor(67, 32, 100); break;
					case 'm': view->SetHighColor(131, 56, 170); break;
					case 'l': view->SetHighColor(205, 110, 222); break;
					default: view->SetHighColor(53, 43, 54); break;
				}
				DrawPixel(view, x, y + (resting ? 3 * kScale : 0), column, row);
			}
		}

		if (resting)
			return;

		view->SetHighColor(53, 43, 54);
		constexpr int offsets[] = { -1, 0, 1, 0 };
		const int stride = fLanding.speed == 0 ? offsets[fWalk.gait / 2] : 1;
		DrawPixel(view, x, y, 6, 10);
		DrawPixel(view, x, y, 12, 10);
		DrawPixel(view, x, y, 6 + stride, 11);
		DrawPixel(view, x, y, 12 - stride, 11);
		DrawPixel(view, x, y, 6 + stride, 12);
		DrawPixel(view, x, y, 12 - stride, 12);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void DrawPixel(BView* view, float left, float top, int column, int row) {
		if (fWalk.direction < 0)
			column = kColumns - 1 - column;
		const float x = left + column * kScale;
		const float y = top + row * kScale;
		view->FillRect(BRect(x, y, x + kScale - 1, y + kScale - 1));
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	esheep::Walk fWalk;
	static constexpr bigtime_t kRefreshInterval = 15 * 60 * 1000000LL;
	static constexpr bigtime_t kRefreshDuration = 2500000;
	DesktopSnapshot fDesktop;
	BRect fSceneBounds;
	std::vector<esheep::Ledge> fLedges;
	bigtime_t fNextRefresh = 0;
	bigtime_t fRefreshStarted = 0;
	esheep::Landing fLanding;
	bool fFirstFrame = true;
	mutable SpriteSettings fSettings;
	BString fLoadedPath;
	std::unique_ptr<BBitmap> fSprites;
	std::unique_ptr<BBitmap> fFrame;
	BView* fFrameView = nullptr;
};

}

extern "C" _EXPORT BScreenSaver* instantiate_screen_saver(BMessage* settings, image_id image) {
	return new(std::nothrow) SheepSaver(settings, image);
}
//---------------------------------------------------------------------------------------------------------------------------------//


