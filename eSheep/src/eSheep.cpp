#include "Walk.h"

#include <Application.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>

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
	SheepView() : BView(BRect(0, 0, kWidth - 1, kHeight - 1),
		"sheep", B_FOLLOW_NONE, B_WILL_DRAW | B_PULSE_NEEDED) {
		SetViewColor(35, 51, 60);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void Pulse() override {
		BScreen screen(Window());
		if (!screen.IsValid())
			return;

		const BRect frame = screen.Frame();
		fWalk.Step(frame.IntegerWidth() - (kWidth - 1));
		Window()->MoveTo(frame.left + fWalk.x,
			std::max(frame.top, frame.bottom - (kHeight - 1)));
		Invalidate();
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void Draw(BRect) override {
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
};

class SheepApplication : public BApplication {
public:
	SheepApplication() : BApplication(kSignature) {
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void ReadyToRun() override {
		BScreen screen;
		if (!screen.IsValid()) {
			PostMessage(B_QUIT_REQUESTED);
			return;
		}

		const BRect frame = screen.Frame();
		const float top = std::max(frame.top, frame.bottom - (kHeight - 1));
		auto* window = new BWindow(
			BRect(frame.left, top, frame.left + kWidth - 1, top + kHeight - 1),
			"eSheep", B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_MOVABLE | B_NOT_RESIZABLE | B_AVOID_FOCUS);
		window->AddChild(new SheepView());
		window->SetPulseRate(40000);
		window->Show();
	}
//---------------------------------------------------------------------------------------------------------------------------------//


};

}

int main() {
	SheepApplication app;
	app.Run();
	return 0;
}
//---------------------------------------------------------------------------------------------------------------------------------//


