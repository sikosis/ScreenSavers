#include "../src/Landing.h"
#include "../src/SpriteSheet.h"
#include "../src/Walk.h"

#include <cassert>
#include <vector>

int main() {
	const std::array<esheep::Ledge, 2> ledges {{
		{ 10, 40, 30 }, { 30, 70, 60 }
	}};
	esheep::Landing landing;
	for (int tick = 0; tick < 20; ++tick)
		landing.Step(35, 100, ledges);
	assert(landing.foot == 30 && landing.speed == 0);
	landing.Step(41, 100, ledges);
	assert(landing.foot > 30 && landing.foot < 60);
	for (int tick = 0; tick < 20; ++tick)
		landing.Step(41, 100, ledges);
	assert(landing.foot == 60 && landing.speed == 0);
	for (int tick = 0; tick < 20; ++tick)
		landing.Step(80, 100, ledges);
	assert(landing.foot == 100 && landing.speed == 0);
	landing = {};
	const std::vector<esheep::Ledge> noWindows;
	for (int tick = 0; tick < 30; ++tick)
		landing.Step(35, 100, noWindows);
	assert(landing.foot == 100 && landing.speed == 0);

	const std::vector<esheep::Ledge> snapshotLedges {{ 0.25f, 0.75f, 0.5f }};
	for (float height : { 100.0f, 200.0f }) {
		landing = { 10, 0 };
		for (int tick = 0; tick < 30; ++tick)
			landing.Step(0.5f, 10 + height, snapshotLedges, 10, height);
		assert(landing.foot == 10 + height / 2 && landing.speed == 0);
	}

	assert(esheep::SpriteFrameSize(128, 64) == 32);
	assert(esheep::SpriteFrameSize(512, 256) == 128);
	assert(esheep::SpriteFrameSize(516, 258) == 0);
	assert(esheep::SpriteFrameSize(128, 32) == 0);
	assert(esheep::SpriteFrameSize(129, 64) == 0);
	assert(esheep::SpriteFrameSize(0, 0) == 0);

	esheep::Walk walk;
	walk.Step(3);
	assert(walk.x == 2 && walk.direction == 1 && walk.gait == 1);
	walk.Step(3);
	assert(walk.x == 3 && walk.direction == -1);
	walk.Step(3);
	assert(walk.x == 1 && walk.direction == -1);
	walk.Step(3);
	assert(walk.x == 0 && walk.direction == 1);

	for (int step = 0; step < 4; ++step)
		walk.Step(100);
	assert(walk.gait == 0);
	walk.Step(1);
	assert(walk.x == 1 && walk.direction == -1);
	walk.Step(-1);
	assert(walk.x == 0 && walk.gait == 0);
	walk.Step(4);
	assert(walk.x == 0 && walk.direction == 1);

	for (int tick = 0; tick < esheep::Walk::kWalkTicksBeforeRest - 1; ++tick)
		assert(!walk.Rest(true));
	assert(!walk.Rest(false));
	for (int tick = 0; tick < esheep::Walk::kRestTicks; ++tick)
		assert(walk.Rest(true));
	assert(!walk.Rest(true));

	esheep::Walk interrupted;
	for (int tick = 0; tick < esheep::Walk::kWalkTicksBeforeRest - 1; ++tick)
		assert(!interrupted.Rest(true));
	assert(interrupted.Rest(true));
	assert(!interrupted.Rest(false));
	assert(!interrupted.Rest(true));
}
//---------------------------------------------------------------------------------------------------------------------------------//


