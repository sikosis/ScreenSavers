#include "DesktopSnapshot.h"
#include "Landing.h"
#include "SpriteBitmap.h"
#include "Walk.h"

#include <Autolock.h>
#include <Bitmap.h>
#include <CheckBox.h>
#include <FindDirectory.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <Locker.h>
#include <Message.h>
#include <OS.h>
#include <Path.h>
#include <ScreenSaver.h>
#include <StringView.h>
#include <View.h>

#include <cmath>
#include <memory>
#include <new>
#include <utility>

namespace {

constexpr char kDefaultSprite[] = "eSheep/eSheep64-walk-local.png";
constexpr char kCaptureSetting[] = "capture_desktop";
constexpr uint32 kCaptureDesktop = 'esCD';
struct SpriteSettings {
	BLocker lock;
	bool captureDesktop = false;
};

class SheepConfig : public BView {
public:
	explicit SheepConfig(SpriteSettings& settings)
		: BView("esheep settings", 0), fSettings(settings) {
		fCapture = new BCheckBox("Show a desktop snapshot",
			new BMessage(kCaptureDesktop));
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_DEFAULT_SPACING)
			.Add(fCapture)
			.Add(new BStringView("capture notice",
				"Open windows may be visible while the saver runs."))
			.AddGlue();
		BAutolock lock(fSettings.lock);
		fCapture->SetValue(fSettings.captureDesktop ? B_CONTROL_ON : B_CONTROL_OFF);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void AttachedToWindow() override {
		fCapture->SetTarget(this);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void MessageReceived(BMessage* message) override {
		if (message->what == kCaptureDesktop) {
			BAutolock lock(fSettings.lock);
			fSettings.captureDesktop = fCapture->Value() == B_CONTROL_ON;
		} else
			BView::MessageReceived(message);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


private:
	SpriteSettings& fSettings;
	BCheckBox* fCapture;
};

class SheepSaver : public BScreenSaver {
public:
	SheepSaver(BMessage* settings, image_id image)
		: BScreenSaver(settings, image) {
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
		return settings->AddBool(kCaptureSetting, fSettings.captureDesktop);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	status_t StartSaver(BView* view, bool preview) override {
		if (!view)
			return B_BAD_VALUE;

		fWalk = {};
		fFirstFrame = true;
		fSprites.reset();
		for (directory_which directory : { B_USER_NONPACKAGED_DATA_DIRECTORY,
				B_USER_DATA_DIRECTORY, B_SYSTEM_DATA_DIRECTORY }) {
			BPath spritePath;
			if (find_directory(directory, &spritePath) == B_OK
				&& spritePath.Append(kDefaultSprite) == B_OK)
				fSprites = LoadSprites(spritePath.Path());
			if (fSprites)
				break;
		}
		if (!fSprites)
			return B_BAD_DATA;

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
		const BRect bounds = view->Bounds();
		const int width = (fSprites->Bounds().IntegerWidth() + 1) / 4;
		const int height = width;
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

		const BRect destination(x, y, x + width - 1, y + height - 1);
		BRect source(0, 0, width - 1, height - 1);
		source.OffsetBy(width * (resting ? 0 : fWalk.gait / 2),
			fWalk.direction < 0 ? height : 0);
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		view->DrawBitmap(fSprites.get(), source, destination);
		view->SetDrawingMode(B_OP_COPY);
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


	esheep::Walk fWalk;
	static constexpr bigtime_t kRefreshInterval = 15 * 60 * 1000000LL;
	static constexpr bigtime_t kRefreshDuration = 2500000;
	DesktopSnapshot fDesktop;
	bigtime_t fNextRefresh = 0;
	bigtime_t fRefreshStarted = 0;
	esheep::Landing fLanding;
	bool fFirstFrame = true;
	mutable SpriteSettings fSettings;
	std::unique_ptr<BBitmap> fSprites;
	std::unique_ptr<BBitmap> fFrame;
	BView* fFrameView = nullptr;
};

}

extern "C" _EXPORT BScreenSaver* instantiate_screen_saver(BMessage* settings, image_id image) {
	return new(std::nothrow) SheepSaver(settings, image);
}
//---------------------------------------------------------------------------------------------------------------------------------//


