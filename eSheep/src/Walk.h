#ifndef ESHEEP_WALK_H
#define ESHEEP_WALK_H

#include <algorithm>

namespace esheep {

struct Walk {
	static constexpr int kWalkTicksBeforeRest = 150;
	static constexpr int kRestTicks = 50;

	int x = 0;
	int direction = 1;
	int gait = 0;
	int groundedTicks = 0;
	int restTicksLeft = 0;

	bool Rest(bool grounded) {
		if (!grounded) {
			restTicksLeft = 0;
			return false;
		}
		if (restTicksLeft > 0) {
			--restTicksLeft;
			return true;
		}
		if (++groundedTicks < kWalkTicksBeforeRest)
			return false;

		groundedTicks = 0;
		restTicksLeft = kRestTicks - 1;
		return true;
	}
//---------------------------------------------------------------------------------------------------------------------------------//



	void Step(int travel) {
		if (travel <= 0) {
			x = 0;
			gait = 0;
			return;
		}

		x = std::clamp(x + 2 * direction, 0, travel);
		if (x == 0)
			direction = 1;
		else if (x == travel)
			direction = -1;
		gait = (gait + 1) % 8;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


};

}

#endif
