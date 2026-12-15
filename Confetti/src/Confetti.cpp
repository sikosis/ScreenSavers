#include "Burst.h"

#include <GraphicsDefs.h>
#include <OS.h>
#include <ScreenSaver.h>
#include <View.h>

#include <algorithm>
#include <new>

namespace {

constexpr rgb_color kColours[] = {
	{ 135, 113, 255, 255 }, { 191, 164, 255, 255 }, { 92, 169, 255, 255 },
	{ 87, 227, 207, 255 }, { 250, 110, 172, 255 }, { 255, 209, 107, 255 },
	{ 242, 237, 255, 255 }
};

class ConfettiSaver : public BScreenSaver {
public:
	ConfettiSaver(BMessage* settings, image_id image)
		: BScreenSaver(settings, image) {
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	status_t StartSaver(BView* view, bool) override {
		if (!view)
			return B_BAD_VALUE;
		fRandom.seed(static_cast<unsigned>(system_time()));
		fBurst = confetti::MakeBurst(fRandom);
		fStarted = system_time();
		SetTickSize(16667);
		return B_OK;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


	void Draw(BView* view, int32) override {
		const bigtime_t now = system_time();
		float elapsed = (now - fStarted) / 1000000.f;
		if (elapsed >= confetti::kCycle) {
			fStarted = now;
			fBurst = confetti::MakeBurst(fRandom);
			elapsed = 0;
		}

		const BRect bounds = view->Bounds();
		view->SetDrawingMode(B_OP_COPY);
		view->SetHighColor(13, 12, 24);
		view->FillRect(bounds);
		const float scale = std::max(1.f, bounds.Height());
		const float size = std::clamp(scale / 100.f, 2.f, 14.f);
		for (const auto& piece : fBurst) {
			const float age = elapsed - piece.delay;
			if (age < 0)
				continue;
			const auto position = confetti::At(piece, age);
			const BPoint centre(bounds.left + bounds.Width() * 0.68f + position.x * scale,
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
	bigtime_t fStarted = 0;
};

}

extern "C" _EXPORT BScreenSaver* instantiate_screen_saver(BMessage* settings, image_id image) {
	return new(std::nothrow) ConfettiSaver(settings, image);
}
//---------------------------------------------------------------------------------------------------------------------------------//

