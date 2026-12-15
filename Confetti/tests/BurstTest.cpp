#include "../src/Burst.h"

#include <cassert>

int main() {
	std::mt19937 random(42);
	const auto burst = confetti::MakeBurst(random);
	assert(burst.front().delay < 0.29f);
	assert(burst.back().delay > 1.6f);
	assert(burst.front().origin > burst.back().origin);
	assert(burst.front().vy < 0);
	assert(confetti::At(burst.front(), 0.1f).y < confetti::At(burst.front(), 0).y);
	assert(confetti::At(burst.front(), 2.f).y > confetti::At(burst.front(), 1.f).y);
	for (const auto& piece : burst) {
		assert(piece.colour >= 0 && piece.colour < 7);
		assert(confetti::At(piece, confetti::kCycle - piece.delay).y > 1.1f);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//

