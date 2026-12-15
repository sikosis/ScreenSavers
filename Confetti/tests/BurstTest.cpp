#include "../src/Burst.h"

#include <cassert>

int main() {
	std::mt19937 random(42);
	const auto burst = confetti::MakeBurst(random);
	assert(burst.front().delay < 0.10f);
	assert(burst.front().vy < 0);
	assert(confetti::At(burst.front(), 0.1f).y < confetti::At(burst.front(), 0).y);
	assert(confetti::At(burst.front(), 2.f).y > confetti::At(burst.front(), 1.f).y);
	for (int sample = 0; sample < 32; ++sample) {
		float left = 1;
		float right = 0;
		const auto sampleBurst = confetti::MakeBurst(random);
		for (std::size_t index = 0; index < sampleBurst.size(); ++index) {
			const auto& piece = sampleBurst[index];
			const float origin = index < 160 ? 0.50f : index < 260 ? 0.23f : 0.77f;
			const float delay = index < 160 ? 0.f : index < 260 ? 0.24f : 0.36f;
			assert(piece.colour >= 0 && piece.colour < 7);
			assert(std::abs(piece.origin - origin) < 0.026f);
			assert(piece.delay >= delay && piece.delay < delay + 0.10f);
			const auto position = confetti::At(piece, 1.f);
			left = std::fmin(left, position.x);
			right = std::fmax(right, position.x);
			assert(confetti::At(piece, confetti::kCycle - piece.delay).y > 1.1f);
		}
		assert(left < 0.30f && right > 0.70f);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//

