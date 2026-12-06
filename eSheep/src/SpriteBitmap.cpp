#include "SpriteBitmap.h"
#include "SpriteSheet.h"

#include <Bitmap.h>
#include <File.h>
#include <TranslationUtils.h>

std::unique_ptr<BBitmap> LoadSprites(const char* path) {
	if (!path || !path[0])
		return nullptr;

	BFile file(path, B_READ_ONLY);
	std::unique_ptr<BBitmap> sprites(file.InitCheck() == B_OK
		? BTranslationUtils::GetBitmap(&file) : nullptr);
	if (!sprites || !sprites->IsValid())
		return nullptr;

	const int width = sprites->Bounds().IntegerWidth() + 1;
	const int height = sprites->Bounds().IntegerHeight() + 1;
	if (esheep::SpriteFrameSize(width, height) == 0)
		return nullptr;

	return sprites;
}
//---------------------------------------------------------------------------------------------------------------------------------//


