#include "Walk.h"

#include <Application.h>
#include <Bitmap.h>
#include <File.h>
#include <Screen.h>
#include <TranslationUtils.h>
#include <View.h>
#include <Window.h>

#include <cstdio>
#include <memory>
#include <utility>

namespace {

constexpr int kScale = 3;
constexpr int kColumns = 16;
constexpr int kRows = 10;
constexpr int kWidth = kColumns * kScale;
constexpr int kHeight = kRows * kScale;
constexpr char kSignature[] = "application/x-vnd.sikosis-eSheep";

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

class SheepView : public BView {
public:
	SheepView(BRect bounds, std::unique_ptr<BBitmap> sprites)
		: BView(bounds, "sheep", B_FOLLOW_NONE, B_WILL_DRAW | B_PULSE_NEEDED),
		fSprites(std::move(sprites)) {
		SetViewColor(35, 51, 60);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void Pulse() override {
		BScreen screen(Window());
		if (!screen.IsValid())
			return;

		const BRect frame = screen.Frame();
		fWalk.Step(frame.IntegerWidth() - Bounds().IntegerWidth());
		Window()->MoveTo(frame.left + fWalk.x,
			std::max(frame.top, frame.bottom - Bounds().Height()));
		Invalidate();
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void Draw(BRect) override {
		if (fSprites) {
			SetHighColor(ViewColor());
			FillRect(Bounds());
			const int size = Bounds().IntegerWidth() + 1;
			BRect source = Bounds();
			source.OffsetBy(size * (fWalk.gait / 2),
				fWalk.direction < 0 ? size : 0);
			SetDrawingMode(B_OP_ALPHA);
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			DrawBitmap(fSprites.get(), source, Bounds());
			SetDrawingMode(B_OP_COPY);
			return;
		}

		for (int row = 0; row < kRows; ++row) {
			for (int column = 0; column < kColumns; ++column) {
				const char pixel = kBody[row][column];
				if (pixel == '.')
					continue;
				if (pixel == 'w')
					SetHighColor(248, 233, 196);
				else if (pixel == 's')
					SetHighColor(187, 138, 111);
				else
					SetHighColor(19, 25, 32);
				DrawPixel(column, row);
			}
		}

		SetHighColor(19, 25, 32);
		const bool stride = fWalk.gait < 4;
		DrawPixel(4, 7);
		DrawPixel(10, 7);
		DrawPixel(stride ? 4 : 5, 8);
		DrawPixel(stride ? 11 : 10, 8);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void MouseDown(BPoint) override {
		be_app->PostMessage(B_QUIT_REQUESTED);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


private:
	void DrawPixel(int column, int row) {
		if (fWalk.direction < 0)
			column = kColumns - 1 - column;
		const int x = column * kScale;
		const int y = row * kScale;
		FillRect(BRect(x, y, x + kScale - 1, y + kScale - 1));
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	esheep::Walk fWalk;
	std::unique_ptr<BBitmap> fSprites;
};

class SheepApplication : public BApplication {
public:
	SheepApplication() : BApplication(kSignature) {
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void SetSprites(std::unique_ptr<BBitmap> sprites) {
		fSprites = std::move(sprites);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void ReadyToRun() override {
		BScreen screen;
		if (!screen.IsValid()) {
			PostMessage(B_QUIT_REQUESTED);
			return;
		}

		const BRect frame = screen.Frame();
		const int width = fSprites
			? (fSprites->Bounds().IntegerWidth() + 1) / 4 : kWidth;
		const int height = fSprites ? width : kHeight;
		const float top = std::max(frame.top, frame.bottom - (height - 1));
		auto* window = new BWindow(
			BRect(frame.left, top, frame.left + width - 1, top + height - 1),
			"eSheep", B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_MOVABLE | B_NOT_RESIZABLE | B_AVOID_FOCUS);
		window->AddChild(new SheepView(BRect(0, 0, width - 1, height - 1),
			std::move(fSprites)));
		window->SetPulseRate(40000);
		window->Show();
	}
//---------------------------------------------------------------------------------------------------------------------------------//


private:
	std::unique_ptr<BBitmap> fSprites;
};

}

int main(int argc, char** argv) {
	if (argc > 2) {
		std::fprintf(stderr, "Usage: eSheep [walking-sprites.png]\n");
		return 1;
	}

	SheepApplication app;
	if (argc == 2) {
		BFile file(argv[1], B_READ_ONLY);
		std::unique_ptr<BBitmap> sprites(file.InitCheck() == B_OK
			? BTranslationUtils::GetBitmap(&file) : nullptr);
		if (!sprites || !sprites->IsValid()) {
			std::fprintf(stderr, "eSheep: could not load %s\n", argv[1]);
			return 1;
		}
		const int width = sprites->Bounds().IntegerWidth() + 1;
		const int height = sprites->Bounds().IntegerHeight() + 1;
		if (height < 2 || height % 2 != 0 || width % 4 != 0
			|| width / 4 != height / 2 || width / 4 > 128) {
			std::fprintf(stderr, "eSheep: expected four square frames "
				"across and two rows, up to 128 pixels per frame\n");
			return 1;
		}
		app.SetSprites(std::move(sprites));
	}

	app.Run();
	return 0;
}
//---------------------------------------------------------------------------------------------------------------------------------//


