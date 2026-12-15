#ifndef CONFETTI_BURST_H
#define CONFETTI_BURST_H

#include <array>
#include <cmath>
#include <random>

namespace confetti {

constexpr float kCycle = 8.5f;
constexpr float kGravity = 0.47f;

struct Piece {
	float delay;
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
		const float direction = index % 2 == 0 ? -1.f : 1.f;
		const float angle = direction * (0.20f + 0.47f * wave)
			+ (unit(random) - 0.5f) * 0.42f;
		const float speed = 0.52f + unit(random) * 0.82f;
		burst[index] = { wave * 0.18f + unit(random) * 0.11f,
			std::sin(angle) * speed, -std::cos(angle) * speed,
			(unit(random) - 0.5f) * 12.f, unit(random) * 6.28f,
			0.55f + unit(random) * 0.75f, static_cast<int>(random() % 7),
			index % 4 == 0 };
	}
	return burst;
}
//---------------------------------------------------------------------------------------------------------------------------------//


inline Position At(const Piece& piece, float age) {
	const float drift = (1.f - std::exp(-0.65f * age)) / 0.65f;
	return { piece.vx * drift + 0.035f * std::sin(age * 5.f) * age,
		0.09f + piece.vy * age + 0.5f * kGravity * age * age };
}
//---------------------------------------------------------------------------------------------------------------------------------//

}

#endif
