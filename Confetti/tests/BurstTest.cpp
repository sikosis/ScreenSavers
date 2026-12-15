#include "../src/Burst.h"

#include <cassert>

int main() {
	std::mt19937 random(42);
	const auto burst = confetti::MakeBurst(random);
	assert(burst.front().delay < 0.12f);
	assert(burst.back().delay > 0.85f);
	assert(burst.front().vy < 0);
	assert(confetti::At(burst.front(), 0.2f).y < confetti::At(burst.front(), 0).y);
	for (const auto& piece : burst) {
		assert(piece.colour >= 0 && piece.colour < 7);
		assert(confetti::At(piece, confetti::kCycle - piece.delay).y > 1.1f);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//

