#include "../src/Walk.h"

#include <cassert>

int main() {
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


