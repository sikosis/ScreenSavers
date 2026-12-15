#include "Burst.h"

#include <GraphicsDefs.h>
#include <LayoutBuilder.h>
#include <Message.h>
#include <OS.h>
#include <ScreenSaver.h>
#include <Slider.h>
#include <View.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <new>

namespace {

constexpr char kSpeedSetting[] = "speed_percent";
constexpr uint32 kSpeedChanged = 'cfSp';

constexpr rgb_color kColours[] = {
	{ 135, 113, 255, 255 }, { 191, 164, 255, 255 }, { 92, 169, 255, 255 },
	{ 87, 227, 207, 255 }, { 250, 110, 172, 255 }, { 255, 209, 107, 255 },
	{ 242, 237, 255, 255 }
};

class ConfettiConfig : public BView {
public:
	explicit ConfettiConfig(const std::shared_ptr<std::atomic<int32>>& speed)
		: BView("Confetti settings", 0), fSpeed(speed) {
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		fSlider = new BSlider("speed", "Animation speed", new BMessage(kSpeedChanged),
			confetti::kSlowest, confetti::kFastest, B_HORIZONTAL);
		fSlider->SetModificationMessage(new BMessage(kSpeedChanged));
		fSlider->SetLimitLabels("Slower", "Faster");
		fSlider->SetValue(fSpeed->load());
		BLayoutBuilder::Group<>(this, B_VERTICAL)
			.SetInsets(B_USE_WINDOW_INSETS)
			.Add(fSlider)
			.AddGlue();
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void AttachedToWindow() override {
		fSlider->SetTarget(this);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void MessageReceived(BMessage* message) override {
		if (message->what == kSpeedChanged)
			fSpeed->store(fSlider->Value());
		else
			BView::MessageReceived(message);
	}
//---------------------------------------------------------------------------------------------------------------------------------//


private:
	std::shared_ptr<std::atomic<int32>> fSpeed;
	BSlider* fSlider;
};

class ConfettiSaver : public BScreenSaver {
public:
	ConfettiSaver(BMessage* settings, image_id image)
		: BScreenSaver(settings, image) {
		int32 speed;
		if (settings && settings->FindInt32(kSpeedSetting, &speed) == B_OK)
			fSpeed->store(std::clamp(speed, int32(confetti::kSlowest), int32(confetti::kFastest)));
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void StartConfig(BView* view) override {
		BLayoutBuilder::Group<>(view, B_VERTICAL).Add(new ConfettiConfig(fSpeed));
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	status_t SaveState(BMessage* settings) const override {
		return settings ? settings->AddInt32(kSpeedSetting, fSpeed->load()) : B_BAD_VALUE;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	status_t StartSaver(BView* view, bool) override {
		if (!view)
			return B_BAD_VALUE;
		fRandom.seed(static_cast<unsigned>(system_time()));
		fBurst = confetti::MakeBurst(fRandom);
		fLastFrame = system_time();
		fElapsed = 0;
		SetTickSize(16667);
		return B_OK;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void Draw(BView* view, int32) override {
		if (!view)
			return;
		const bigtime_t now = system_time();
		fElapsed += (now - fLastFrame) / 1000000.f * (fSpeed->load() / 100.f);
		fLastFrame = now;
		if (fElapsed >= confetti::kCycle) {
			fBurst = confetti::MakeBurst(fRandom);
			fElapsed = std::fmod(fElapsed, confetti::kCycle);
		}

		const BRect bounds = view->Bounds();
		view->SetDrawingMode(B_OP_COPY);
		view->SetHighColor(13, 12, 24);
		view->FillRect(bounds);
		const float scale = std::max(1.f, bounds.Height());
		const float size = std::clamp(scale / 100.f, 2.f, 14.f);
		for (const auto& piece : fBurst) {
			const float age = fElapsed - piece.delay;
			if (age < 0)
				continue;
			const auto position = confetti::At(piece, age);
			const BPoint centre(bounds.left + position.x * bounds.Width(),
				bounds.top + position.y * scale);
			const float length = piece.size * size;
			if (centre.x < bounds.left - length || centre.x > bounds.right + length
				|| centre.y < bounds.top - length || centre.y > bounds.bottom + length)
				continue;

			view->SetHighColor(kColours[piece.colour]);
			if (piece.dot) {
				view->FillEllipse(centre, length * 0.32f, length * 0.32f);
			} else {
				const float angle = piece.phase + age * piece.spin;
				const float width = length * (0.12f + 0.32f * std::abs(std::cos(angle * 0.7f)));
				const BPoint along(std::cos(angle) * length, std::sin(angle) * length);
				const BPoint across(-std::sin(angle) * width, std::cos(angle) * width);
				const BPoint vertices[] = { centre + along + across, centre + along - across,
					centre - along - across, centre - along + across };
				view->FillPolygon(vertices, 4);
			}
		}
	}
//---------------------------------------------------------------------------------------------------------------------------------//


private:
	std::mt19937 fRandom;
	confetti::Burst fBurst{};
	std::shared_ptr<std::atomic<int32>> fSpeed
		= std::make_shared<std::atomic<int32>>(confetti::kNormal);
	bigtime_t fLastFrame = 0;
	float fElapsed = 0;
};

}

extern "C" _EXPORT BScreenSaver* instantiate_screen_saver(BMessage* settings, image_id image) {
	return new(std::nothrow) ConfettiSaver(settings, image);
}
//---------------------------------------------------------------------------------------------------------------------------------//

