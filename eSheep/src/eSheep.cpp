#include "Landing.h"
#include "SpriteBitmap.h"
#include "Walk.h"

#include <Autolock.h>
#include <Bitmap.h>
#include <Button.h>
#include <Entry.h>
#include <FilePanel.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <Locker.h>
#include <Message.h>
#include <Messenger.h>
#include <Path.h>
#include <ScreenSaver.h>
#include <String.h>
#include <StringView.h>
#include <View.h>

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
constexpr uint32 kChoose = 'esCH';
constexpr uint32 kUseBuiltIn = 'esBI';

constexpr char kBody[kRows][kColumns + 1] = {
	".....oo..ooo..........",
	"...oohhoohhhoo........",
	"..ohhhhhwhhwwhoo..oo..",
	".oohwhhwwhhwwhho.oppo.",
	".owwhhhwwwhwwwhhoocco.",
	"oowwwwwwwwwwwwhocccko.",
	".odwwdwwwwdwwwoccccco.",
	"..oddddddddwwdoccpcco.",
	"...oodddddddoooooo....",
	".....oooooooo.........",
	"......................",
	"......................",
	"......................"
};

void DrawDesktopWindow(BView* view, BRect frame, const char* title) {
	view->SetHighColor(33, 63, 77);
	BRect shadow(frame);
	shadow.OffsetBy(3, 4);
	view->FillRect(shadow);
	view->SetHighColor(226, 234, 232);
	view->FillRect(frame);
	view->SetHighColor(153, 181, 188);
	for (float y = frame.top + 21; y < frame.bottom - 4; y += 8)
		view->StrokeLine(BPoint(frame.left + 5, y),
			BPoint(frame.left + frame.Width() * 0.66f, y));
	view->SetHighColor(250, 195, 77);
	view->FillRect(BRect(frame.left, frame.top,
		frame.right, std::min(frame.top + 14, frame.bottom)));
	if (frame.Width() > 58 && frame.Height() > 15) {
		view->SetHighColor(55, 48, 36);
		view->DrawString(title, BPoint(frame.left + 5, frame.top + 11));
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


struct SpriteSettings {
	BLocker lock;
	BString path;
};

class SheepConfig : public BView {
public:
	explicit SheepConfig(SpriteSettings& settings)
		: BView("esheep settings", 0), fSettings(settings) {
		fChoose = new BButton("Choose sprite sheet…",
			new BMessage(kChoose));
		fBuiltIn = new BButton("Use built-in sheep", new BMessage(kUseBuiltIn));
		fStatus = new BStringView("sprite status", "Built-in sheep");
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_DEFAULT_SPACING)
			.Add(new BStringView("sprite label", "Sheep artwork"))
			.Add(fStatus)
			.Add(fChoose)
			.Add(fBuiltIn)
			.AddGlue();
		BAutolock lock(fSettings.lock);
		if (fSettings.path.Length() != 0)
			fStatus->SetText("Custom sprite sheet selected");
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void AttachedToWindow() override {
		fChoose->SetTarget(this);
		fBuiltIn->SetTarget(this);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void MessageReceived(BMessage* message) override {
		switch (message->what) {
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
	std::unique_ptr<BFilePanel> fPanel;
};

class SheepSaver : public BScreenSaver {
public:
	SheepSaver(BMessage* settings, image_id image)
		: BScreenSaver(settings, image) {
		const char* path;
		if (settings && settings->FindString(kSpritePath, &path) == B_OK)
			fSettings.path = path;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void StartConfig(BView* view) override {
		BLayoutBuilder::Group<>(view, B_VERTICAL)
			.Add(new SheepConfig(fSettings));
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	status_t SaveState(BMessage* settings) const override {
		BAutolock lock(fSettings.lock);
		return settings ? settings->AddString(kSpritePath, fSettings.path.String())
			: B_BAD_VALUE;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	status_t StartSaver(BView* view, bool) override {
		if (!view)
			return B_BAD_VALUE;

		fWalk = {};
		fFirstFrame = true;
		fLoadedPath = "";
		fSprites.reset();
		view->SetViewColor(B_TRANSPARENT_COLOR);
		SetTickSize(40000);
		return B_OK;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void StopSaver() override {
		fSprites.reset();
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void Draw(BView* view, int32) override {
		if (!view)
			return;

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
		const float floor = bounds.top + bounds.Height() * 0.94f;
		const BRect high(bounds.left + bounds.Width() * 0.14f,
			bounds.top + bounds.Height() * 0.43f,
			bounds.left + bounds.Width() * 0.50f,
			bounds.top + bounds.Height() * 0.65f);
		const BRect low(bounds.left + bounds.Width() * 0.45f,
			bounds.top + bounds.Height() * 0.69f,
			bounds.left + bounds.Width() * 0.80f,
			bounds.top + bounds.Height() * 0.90f);
		const std::array<esheep::Ledge, 2> ledges {{
			{ high.left, high.right, high.top },
			{ low.left, low.right, low.top }
		}};
		const int previousDirection = fWalk.direction;
		fWalk.Step(travel);
		if (fFirstFrame || previousDirection != fWalk.direction) {
			fWalk.x = fWalk.direction > 0 ? travel / 4 : travel * 3 / 4;
			fLanding = { std::min(floor, bounds.top + height), 0 };
			fFirstFrame = false;
		}
		const float x = bounds.left + fWalk.x;
		fLanding.Step(x + width * 0.5f, floor, ledges);
		const float y = std::max(bounds.top, fLanding.foot - height + 1);
		view->SetDrawingMode(B_OP_COPY);
		view->SetHighColor(48, 111, 130);
		view->FillRect(bounds);
		DrawDesktopWindow(view, low, "Terminal");
		DrawDesktopWindow(view, high, "Tracker");
		view->SetHighColor(183, 201, 205);
		view->FillRect(BRect(bounds.left, floor, bounds.right, bounds.bottom));

		if (fSprites) {
			const BRect destination(x, y, x + width - 1, y + height - 1);
			BRect source(0, 0, width - 1, height - 1);
			source.OffsetBy(width * (fWalk.gait / 2),
				fWalk.direction < 0 ? height : 0);
			view->SetDrawingMode(B_OP_ALPHA);
			view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			view->DrawBitmap(fSprites.get(), source, destination);
			view->SetDrawingMode(B_OP_COPY);
			return;
		}

		for (int row = 0; row < kRows; ++row) {
			for (int column = 0; column < kColumns; ++column) {
				const char pixel = kBody[row][column];
				if (pixel == '.')
					continue;
				switch (pixel) {
					case 'h': view->SetHighColor(255, 250, 224); break;
					case 'w': view->SetHighColor(241, 227, 194); break;
					case 'd': view->SetHighColor(193, 176, 153); break;
					case 'c': view->SetHighColor(149, 105, 85); break;
					case 'p': view->SetHighColor(221, 161, 147); break;
					case 'k': view->SetHighColor(17, 22, 29); break;
					default: view->SetHighColor(53, 43, 54); break;
				}
				DrawPixel(view, x, y, column, row);
			}
		}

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


private:
	void DrawPixel(BView* view, float left, float top, int column, int row) {
		if (fWalk.direction < 0)
			column = kColumns - 1 - column;
		const float x = left + column * kScale;
		const float y = top + row * kScale;
		view->FillRect(BRect(x, y, x + kScale - 1, y + kScale - 1));
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	esheep::Walk fWalk;
	esheep::Landing fLanding;
	bool fFirstFrame = true;
	mutable SpriteSettings fSettings;
	BString fLoadedPath;
	std::unique_ptr<BBitmap> fSprites;
};

}

extern "C" _EXPORT BScreenSaver* instantiate_screen_saver(BMessage* settings, image_id image) {
	return new(std::nothrow) SheepSaver(settings, image);
}
//---------------------------------------------------------------------------------------------------------------------------------//


