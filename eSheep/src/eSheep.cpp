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
#include <FindDirectory.h>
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
constexpr char kDefaultSprite[] = "eSheep/eSheep64-walk-local.png";
constexpr char kCaptureSetting[] = "capture_desktop";
constexpr uint32 kCaptureDesktop = 'esCD';
constexpr uint32 kChoose = 'esCH';
constexpr uint32 kUseBuiltIn = 'esBI';

constexpr char kBody[kRows][kColumns + 1] = {
	".....ooooooooo........",
	"...oohhhhhhhhovvvo....",
	"..ohhhhhhhhhvlllmvo...",
	".ohhhhhhhhhvlvvllvo...",
	".ohhhhwwhhhvlvlmlvo...",
	"owhhhwwwwwdovmmvvooo..",
	"owhwwwwwwwwdovolceko..",
	".owwwwwwwwddoocccckco.",
	"..oddddddddocccccccpo.",
	"....oooooo..oooooooo..",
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
		fBuiltIn = new BButton("Use default sheep", new BMessage(kUseBuiltIn));
		fStatus = new BStringView("sprite status", "Default sheep");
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
				fStatus->SetText("Default sheep");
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
		if (fFirstFrame || path != fLoadedPath) {
			fSprites = LoadSprites(path.String());
			if (!fSprites) {
				BPath defaultPath;
				if (find_directory(B_USER_NONPACKAGED_DATA_DIRECTORY, &defaultPath) == B_OK
					&& defaultPath.Append(kDefaultSprite) == B_OK)
					fSprites = LoadSprites(defaultPath.Path());
			}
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
		} else
			DrawBackdrop(view, bounds);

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
		const float centre = (fWalk.x + width * 0.5f)
			/ std::max(1.0f, bounds.Width());
		fLanding.Step(centre, floor, fDesktop.ledges, bounds.top, bounds.Height());
		const float y = std::max(bounds.top, fLanding.foot - height + 1);
		if (!fDesktop.bitmap && fLanding.speed == 0) {
			view->SetHighColor(22, 28, 48);
			view->FillEllipse(BRect(x + width * 0.12f, fLanding.foot - 2,
				x + width * 0.88f, fLanding.foot + 3));
		}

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
					pixel = row == 7 && pixel == 'k' ? 'k' : 'c';
				switch (pixel) {
					case 'h': view->SetHighColor(255, 250, 215); break;
					case 'w': view->SetHighColor(250, 226, 131); break;
					case 'd': view->SetHighColor(213, 173, 78); break;
					case 'c': view->SetHighColor(232, 170, 133); break;
					case 'v': view->SetHighColor(76, 28, 91); break;
					case 'm': view->SetHighColor(159, 55, 170); break;
					case 'l': view->SetHighColor(230, 118, 215); break;
					case 'p': view->SetHighColor(183, 118, 115); break;
					case 'e': view->SetHighColor(255, 253, 245); break;
					case 'k': view->SetHighColor(17, 22, 29); break;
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
		DrawPixel(view, x, y, 9, 10);
		DrawPixel(view, x, y, 6 + stride, 11);
		DrawPixel(view, x, y, 9 - stride, 11);
		if (stride <= 0 || fLanding.speed != 0)
			DrawPixel(view, x, y, 6 + stride, 12);
		if (stride >= 0)
			DrawPixel(view, x, y, 9 - stride, 12);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void DrawBackdrop(BView* view, const BRect& bounds) {
		constexpr int kBands = 40;
		for (int band = 0; band < kBands; ++band) {
			const float progress = static_cast<float>(band) / (kBands - 1);
			const uint8 red = static_cast<uint8>(18 + progress * 54);
			const uint8 green = static_cast<uint8>(25 + progress * 61);
			const uint8 blue = static_cast<uint8>(51 + progress * 67);
			const float top = bounds.top + bounds.Height() * band / kBands;
			const float bottom = bounds.top + bounds.Height() * (band + 1) / kBands;
			view->SetHighColor(red, green, blue);
			view->FillRect(BRect(bounds.left, top, bounds.right, bottom + 1));
		}

		view->SetHighColor(232, 224, 190);
		const float moonSize = std::max(22.0f,
			std::min(bounds.Width(), bounds.Height()) * 0.07f);
		const BPoint moon(bounds.left + bounds.Width() * 0.78f,
			bounds.top + bounds.Height() * 0.20f);
		view->FillEllipse(BRect(moon.x - moonSize, moon.y - moonSize,
			moon.x + moonSize, moon.y + moonSize));
		view->SetHighColor(28, 37, 66);
		view->FillEllipse(BRect(moon.x - moonSize * 0.55f, moon.y - moonSize * 1.05f,
			moon.x + moonSize * 1.15f, moon.y + moonSize * 0.65f));

		constexpr float kStars[][2] = {
			{ 0.08f, 0.12f }, { 0.16f, 0.27f }, { 0.27f, 0.09f },
			{ 0.38f, 0.21f }, { 0.49f, 0.11f }, { 0.61f, 0.30f },
			{ 0.70f, 0.08f }, { 0.89f, 0.29f }, { 0.94f, 0.13f }
		};
		view->SetHighColor(220, 226, 219);
		for (const auto& star : kStars) {
			const float x = bounds.left + bounds.Width() * star[0];
			const float y = bounds.top + bounds.Height() * star[1];
			view->FillRect(BRect(x, y, x + 1, y + 1));
		}

		const float horizon = bounds.top + bounds.Height() * 0.78f;
		view->SetHighColor(38, 51, 70);
		view->FillEllipse(BRect(bounds.left - bounds.Width() * 0.20f, horizon - 70,
			bounds.left + bounds.Width() * 0.58f, bounds.bottom + 90));
		view->FillEllipse(BRect(bounds.left + bounds.Width() * 0.34f, horizon - 55,
			bounds.right + bounds.Width() * 0.18f, bounds.bottom + 80));
		view->SetHighColor(24, 35, 49);
		view->FillEllipse(BRect(bounds.left - bounds.Width() * 0.10f, horizon - 20,
			bounds.left + bounds.Width() * 0.72f, bounds.bottom + 65));
		view->FillEllipse(BRect(bounds.left + bounds.Width() * 0.48f, horizon - 30,
			bounds.right + bounds.Width() * 0.12f, bounds.bottom + 60));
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


