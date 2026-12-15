#include "../src/Burst.h"

#include <cassert>

int main() {
	std::mt19937 random(42);
	for (int sample = 0; sample < 32; ++sample) {
		const auto burst = confetti::MakeBurst(random);
		constexpr std::size_t group = 1 + confetti::kPiecesPerPop;
		for (std::size_t index = 0; index < burst.size(); index += group) {
			const auto& tracer = burst[index];
			const std::size_t phase = index / (group * 2 * confetti::kTracersPerFan);
			assert(tracer.shape == confetti::Piece::Tracer);
			assert(tracer.delay >= phase * confetti::kPhaseInterval);
			assert(tracer.delay < phase * confetti::kPhaseInterval + 0.17f);
			const auto pop = confetti::At(tracer, tracer.lifetime);
			for (std::size_t paper = 1; paper < group; ++paper) {
				const auto& piece = burst[index + paper];
				assert(piece.shape != confetti::Piece::Tracer);
				assert(piece.colour >= 0 && piece.colour < 7);
				assert(piece.delay >= tracer.delay + tracer.lifetime);
				assert(piece.originX == pop.x && piece.originY == pop.y);
				assert(confetti::At(piece, confetti::kCycle - piece.delay).y > 1.1f);
			}
		}
		assert(burst.front().vx < 0 && burst[group * confetti::kTracersPerFan].vx > 0);
		assert(burst[4 * group * confetti::kTracersPerFan].vy > 0);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//

