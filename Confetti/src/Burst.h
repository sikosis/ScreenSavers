#ifndef CONFETTI_BURST_H
#define CONFETTI_BURST_H

#include <array>
#include <cmath>
#include <random>

namespace confetti {

constexpr float kCycle = 8.5f;
constexpr std::size_t kPhases = 6;
constexpr std::size_t kTracersPerFan = 4;
constexpr std::size_t kPiecesPerPop = 42;
constexpr float kPhaseInterval = 0.060f;
constexpr int kSlowest = 50;
constexpr int kNormal = 100;
constexpr int kFastest = 180;

struct Piece {
	float delay;
	float originX;
	float originY;
	float lifetime;
	float acceleration;
	float drag;
	float vx;
	float vy;
	float spin;
	float phase;
	float size;
	int colour;
	enum Shape { Bar, Dot, Pill, Tracer } shape;
};

struct Position {
	float x;
	float y;
};

constexpr std::size_t kTracerCount = kPhases * 2 * kTracersPerFan;
using Burst = std::array<Piece, kTracerCount * (1 + kPiecesPerPop)>;

inline Position At(const Piece& piece, float age) {
	const float drift = -std::expm1(-piece.drag * age) / piece.drag;
	return { piece.originX + piece.vx * drift,
		piece.originY + piece.vy * drift + piece.acceleration * (age - drift) / piece.drag };
}
//---------------------------------------------------------------------------------------------------------------------------------//


inline Burst MakeBurst(std::mt19937& random) {
	constexpr float pi = 3.14159265f;
	std::uniform_real_distribution<float> unit(0, 1);
	Burst burst{};
	std::size_t index = 0;
	for (std::size_t phase = 0; phase < kPhases; ++phase) {
		for (float side : { -1.f, 1.f }) {
			const float direction = side * (pi / 2.f + phase * pi / 5.f);
			for (std::size_t spark = 0; spark < kTracersPerFan; ++spark) {
				const float angle = direction + (unit(random) - 0.5f) * pi / 15.f;
				const float speed = 1.30f + phase * 0.04f + unit(random) * 0.12f;
				const Piece tracer{ phase * kPhaseInterval + spark / 18.f,
					side * 0.012f, 0.f, 0.58f + phase * 0.03f, 0.12f, 0.06f,
					std::sin(angle) * speed, -std::cos(angle) * speed, 6.f,
					0.f, 0.34f, 0, Piece::Tracer };
				burst[index++] = tracer;

				const Position pop = At(tracer, tracer.lifetime);
				for (std::size_t paper = 0; paper < kPiecesPerPop; ++paper) {
					const float bearing = unit(random) * 2.f * pi;
					const float launchSpeed = 0.50f + unit(random) * 0.44f;
					burst[index++] = { tracer.delay + tracer.lifetime + unit(random) * 0.025f,
						pop.x, pop.y, 8.f, 0.32f, 0.34f,
						std::cos(bearing) * launchSpeed, std::sin(bearing) * launchSpeed,
						(unit(random) - 0.5f) * 14.f + 3.f, unit(random) * 2.f * pi,
						0.61f + unit(random) * 0.26f, static_cast<int>(random() % 7),
						static_cast<Piece::Shape>(random() % 3) };
				}
			}
		}
	}
	return burst;
}
//---------------------------------------------------------------------------------------------------------------------------------//


}

#endif
