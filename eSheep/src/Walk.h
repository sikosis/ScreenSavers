#ifndef ESHEEP_WALK_H
#define ESHEEP_WALK_H

#include <algorithm>

namespace esheep {

struct Walk {
	int x = 0;
	int direction = 1;
	int gait = 0;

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
