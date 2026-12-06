#include "../src/SpriteSheet.h"
#include "../src/Walk.h"

#include <cassert>

int main() {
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
}
//---------------------------------------------------------------------------------------------------------------------------------//


