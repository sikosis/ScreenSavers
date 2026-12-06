#include "DesktopSnapshot.h"

#include <Screen.h>

#if __has_include(<WindowInfo.h>)
#include <InterfaceDefs.h>
#include <WindowInfo.h>

#include <cstdlib>
#endif

void DesktopSnapshot::Capture() {
	bitmap.reset();
	ledges.clear();
	BScreen screen;
	if (!screen.IsValid())
		return;

	BBitmap* captured = nullptr;
	const status_t status = screen.GetBitmap(&captured, false);
	bitmap.reset(captured);
	if (status != B_OK || !bitmap || !bitmap->IsValid()) {
		bitmap.reset();
		return;
	}

#if __has_include(<WindowInfo.h>)
	const BRect screenFrame = screen.Frame();
	const float width = std::max(1.0f, screenFrame.Width());
	const float height = std::max(1.0f, screenFrame.Height());
	int32* tokens = nullptr;
	int32 count = 0;
	const status_t windowStatus = BPrivate::get_window_order(current_workspace(),
		&tokens, &count);
	std::unique_ptr<int32, decltype(&std::free)> tokenOwner(tokens, &std::free);
	if (windowStatus != B_OK || !tokens)
		return;

	for (int32 index = 0; index < count; ++index) {
		std::unique_ptr<client_window_info, decltype(&std::free)> info(
			get_window_info(tokens[index]), &std::free);
		if (!info || info->is_mini || info->show_hide_level > 0
			|| info->window_top < screenFrame.top
			|| info->window_top > screenFrame.bottom)
			continue;
		BRect frame(info->window_left, info->window_top,
			info->window_right, info->window_bottom);
		frame = frame & screenFrame;
		if (frame.IsValid()) {
			frame.OffsetBy(-screenFrame.left, -screenFrame.top);
			ledges.push_back({ frame.left / width, frame.right / width,
				frame.top / height });
		}
	}
#endif
}
//---------------------------------------------------------------------------------------------------------------------------------//


