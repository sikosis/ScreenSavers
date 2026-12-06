#ifndef ESHEEP_DESKTOP_SNAPSHOT_H
#define ESHEEP_DESKTOP_SNAPSHOT_H

#include <Bitmap.h>
#include <Rect.h>

#include <memory>
#include <vector>

struct DesktopSnapshot {
	std::unique_ptr<BBitmap> bitmap;
	std::vector<BRect> windows;

	void Capture();
};

#endif
