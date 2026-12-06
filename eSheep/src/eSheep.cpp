#include "SpriteSheet.h"
#include "Walk.h"

#include <Autolock.h>
#include <Bitmap.h>
#include <Button.h>
#include <Entry.h>
#include <File.h>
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
#include <TranslationUtils.h>
#include <View.h>

#include <memory>
#include <new>
#include <utility>

namespace {

constexpr int kScale = 3;
constexpr int kColumns = 16;
constexpr int kRows = 10;
constexpr int kWidth = kColumns * kScale;
constexpr int kHeight = kRows * kScale;
constexpr char kSpritePath[] = "sprite_path";
constexpr uint32 kChoose = 'esCH';
constexpr uint32 kUseBuiltIn = 'esBI';

constexpr char kBody[kRows][kColumns + 1] = {
	"................",
	"....ooooo.......",
	"..oowwwwwoo..o..",
	".owwwwwwwwwooso.",
	".owwwwwwwwwosoo.",
	"..owwwwwwwwooso.",
	"...ooowwooo.oo..",
	"......oo........",
	"................",
	"................"
};

std::unique_ptr<BBitmap> LoadSprites(const char* path) {
	if (!path || !path[0])
		return nullptr;

	BFile file(path, B_READ_ONLY);
	std::unique_ptr<BBitmap> sprites(file.InitCheck() == B_OK
		? BTranslationUtils::GetBitmap(&file) : nullptr);
	if (!sprites || !sprites->IsValid())
		return nullptr;

	const int width = sprites->Bounds().IntegerWidth() + 1;
	const int height = sprites->Bounds().IntegerHeight() + 1;
	if (esheep::SpriteFrameSize(width, height) == 0)
		return nullptr;

	return sprites;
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


	status_t StartSaver(BView* view, bool preview) override {
		if (!view)
			return B_BAD_VALUE;

		fWalk = {};
		fFirstFrame = true;
		fPreview = preview;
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
		if (fFirstFrame) {
			fWalk.x = travel / 2;
			fFirstFrame = false;
		} else
			fWalk.Step(travel);
		const float x = bounds.left + fWalk.x;
		const float verticalTravel = std::max(0.0f, bounds.Height() + 1 - height);
		const float y = bounds.top + verticalTravel * (fPreview ? 0.5f : 0.85f);
		view->SetDrawingMode(B_OP_COPY);
		view->SetLowColor(0, 0, 0);
		view->FillRect(bounds, B_SOLID_LOW);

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
				if (pixel == 'w')
					view->SetHighColor(248, 233, 196);
				else if (pixel == 's')
					view->SetHighColor(187, 138, 111);
				else
					view->SetHighColor(86, 83, 97);
				DrawPixel(view, x, y, column, row);
			}
		}

		view->SetHighColor(127, 121, 132);
		const bool stride = fWalk.gait < 4;
		DrawPixel(view, x, y, 4, 7);
		DrawPixel(view, x, y, 10, 7);
		DrawPixel(view, x, y, stride ? 4 : 5, 8);
		DrawPixel(view, x, y, stride ? 11 : 10, 8);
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
	bool fFirstFrame = true;
	bool fPreview = false;
	mutable SpriteSettings fSettings;
	BString fLoadedPath;
	std::unique_ptr<BBitmap> fSprites;
};

}

extern "C" _EXPORT BScreenSaver* instantiate_screen_saver(BMessage* settings, image_id image) {
	return new(std::nothrow) SheepSaver(settings, image);
}
//---------------------------------------------------------------------------------------------------------------------------------//


