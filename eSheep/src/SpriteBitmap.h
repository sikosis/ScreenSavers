#ifndef ESHEEP_SPRITE_BITMAP_H
#define ESHEEP_SPRITE_BITMAP_H

#include <memory>

class BBitmap;

std::unique_ptr<BBitmap> LoadSprites(const char* path);

#endif
