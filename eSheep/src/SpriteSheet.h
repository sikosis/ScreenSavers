#ifndef ESHEEP_SPRITE_SHEET_H
#define ESHEEP_SPRITE_SHEET_H

namespace esheep {

constexpr int SpriteFrameSize(int width, int height) {
	if (width < 4 || height < 2 || width % 4 != 0 || height % 2 != 0)
		return 0;

	const int size = width / 4;
	return size == height / 2 && size <= 128 ? size : 0;
}
//---------------------------------------------------------------------------------------------------------------------------------//


}

#endif
