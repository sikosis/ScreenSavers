#ifndef ESHEEP_LANDING_H
#define ESHEEP_LANDING_H

#include <algorithm>
#include <array>

namespace esheep {

struct Ledge {
	float left;
	float right;
	float top;
};

struct Landing {
	float foot = 0;
	float speed = 0;

	template<typename Ledges>
	void Step(float centre, float floor, const Ledges& ledges) {
		speed = std::min(speed + 0.65f, 22.0f);
		float support = floor;
		for (const Ledge& ledge : ledges) {
			if (centre >= ledge.left && centre <= ledge.right
				&& foot <= ledge.top)
				support = std::min(support, ledge.top);
		}
		foot = std::min(foot + speed, support);
		if (foot == support)
			speed = 0;
	}
//---------------------------------------------------------------------------------------------------------------------------------//


};

}

#endif
