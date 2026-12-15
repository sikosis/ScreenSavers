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
	for (size_t index = 0; index < burst.size(); ++index) {
		const int wave = index / 60;
		const float origin = 0.74f - wave * 0.096f;
		burst[index] = { wave * 0.33f + unit(random) * 0.29f,
			origin + (unit(random) - 0.5f) * 0.07f,
			(unit(random) - 0.56f) * 0.62f, -0.12f - unit(random) * 0.24f,
			(unit(random) - 0.5f) * 9.f, unit(random) * 6.28f,
			0.55f + unit(random) * 0.75f, static_cast<int>(random() % 7),
			index % 4 == 0 };
	}
	return burst;
}
//---------------------------------------------------------------------------------------------------------------------------------//


inline Position At(const Piece& piece, float age) {
	const float drift = (1.f - std::exp(-1.2f * age)) / 1.2f;
	const float flutter = std::sin(age * 4.f + piece.phase) - std::sin(piece.phase);
	return { piece.origin + piece.vx * drift + 0.024f * flutter,
		0.22f + piece.vy * drift + kFallSpeed * (age - drift) };
}
//---------------------------------------------------------------------------------------------------------------------------------//

}

#endif
