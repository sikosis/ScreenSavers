#ifndef CONFETTI_BURST_H
#define CONFETTI_BURST_H

#include <array>
#include <cmath>
#include <random>

namespace confetti {

constexpr float kCycle = 7.f;
constexpr float kFallSpeed = 0.46f;
constexpr int kSlowest = 50;
constexpr int kNormal = 100;
constexpr int kFastest = 180;

struct Piece {
	float delay;
	float origin;
	float vx;
	float vy;
	float spin;
	float phase;
	float size;
	int colour;
	bool dot;
};

struct Position {
	float x;
	float y;
};

using Burst = std::array<Piece, 360>;

inline Burst MakeBurst(std::mt19937& random) {
	std::uniform_real_distribution<float> unit(0, 1);
	Burst burst{};
	struct Launch {
		std::size_t count;
		float origin;
		float delay;
		float spread;
		float drift;
	};
	constexpr Launch launches[] = {
		{ 160, 0.50f, 0.f, 0.36f, 0.f },
		{ 100, 0.23f, 0.24f, 0.23f, 0.05f },
		{ 100, 0.77f, 0.36f, 0.23f, -0.05f }
	};
	std::size_t index = 0;
	for (const auto& launch : launches) {
		for (std::size_t piece = 0; piece < launch.count; ++piece, ++index) {
			const float direction = (unit(random) - 0.5f) * 2.f;
			burst[index] = { launch.delay + unit(random) * 0.10f,
				launch.origin + (unit(random) - 0.5f) * 0.05f,
				direction * launch.spread + launch.drift,
				-0.20f - (1.f - std::abs(direction)) * 0.27f - unit(random) * 0.12f,
				(unit(random) - 0.5f) * 9.f, unit(random) * 6.28f,
				0.55f + unit(random) * 0.75f, static_cast<int>(random() % 7),
				index % 4 == 0 };
		}
	}
	return burst;
}
//---------------------------------------------------------------------------------------------------------------------------------//


inline Position At(const Piece& piece, float age) {
	const float drift = (1.f - std::exp(-1.2f * age)) / 1.2f;
	const float flutter = std::sin(age * 4.f + piece.phase) - std::sin(piece.phase);
	return { piece.origin + piece.vx * drift + 0.024f * flutter,
		0.43f + piece.vy * drift + kFallSpeed * (age - drift) };
}
//---------------------------------------------------------------------------------------------------------------------------------//

}

#endif
