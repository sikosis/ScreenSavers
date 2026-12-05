#include "GodzillaCity.h"

#include "GodzillaCityConfigView.h"

#include <Bitmap.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <OS.h>
#include <View.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <new>


namespace {

const char* const kSpeedKey = "speed";
const char* const kFireKey = "fire";
const char* const kDensityKey = "density";
const char* const kPixelSizeKey = "pixel_size";
const char* const kNightKey = "night";
const char* const kMilitaryKey = "military";
const char* const kTrafficKey = "traffic";

const bigtime_t kFrameInterval = 33333;
const double kPi = 3.14159265358979323846;

const rgb_color kVoidColour = { 4, 6, 11, 255 };
const rgb_color kNightRoad = { 17, 20, 28, 255 };
const rgb_color kNightRoadAlt = { 22, 26, 35, 255 };
const rgb_color kNightPavement = { 42, 48, 58, 255 };
const rgb_color kNightGrass = { 16, 43, 27, 255 };
const rgb_color kNightTree = { 31, 79, 47, 255 };
const rgb_color kNightLane = { 142, 122, 61, 255 };
const rgb_color kNightStreetLight = { 255, 214, 132, 255 };
const rgb_color kNightWindow = { 32, 43, 61, 255 };
const rgb_color kNightWindowLit[3] = {
	{ 255, 203, 104, 255 },
	{ 255, 224, 153, 255 },
	{ 235, 174, 84, 255 }
};
const rgb_color kNightRubble[3] = {
	{ 34, 31, 29, 255 },
	{ 45, 39, 34, 255 },
	{ 27, 26, 25, 255 }
};
const rgb_color kNightBuildings[8] = {
	{ 58, 69, 86, 255 },
	{ 72, 61, 82, 255 },
	{ 49, 80, 87, 255 },
	{ 86, 62, 55, 255 },
	{ 61, 68, 61, 255 },
	{ 74, 84, 64, 255 },
	{ 55, 58, 78, 255 },
	{ 80, 73, 60, 255 }
};

const rgb_color kDayRoad = { 67, 73, 80, 255 };
const rgb_color kDayRoadAlt = { 76, 82, 88, 255 };
const rgb_color kDayPavement = { 132, 137, 134, 255 };
const rgb_color kDayGrass = { 88, 143, 74, 255 };
const rgb_color kDayTree = { 47, 103, 54, 255 };
const rgb_color kDayLane = { 226, 214, 169, 255 };
const rgb_color kDayWindow = { 96, 125, 139, 255 };
const rgb_color kDayRubble[3] = {
	{ 116, 106, 93, 255 },
	{ 132, 119, 103, 255 },
	{ 101, 94, 84, 255 }
};
const rgb_color kDayBuildings[8] = {
	{ 151, 119, 91, 255 },
	{ 116, 126, 143, 255 },
	{ 148, 139, 116, 255 },
	{ 91, 137, 139, 255 },
	{ 139, 105, 113, 255 },
	{ 133, 128, 91, 255 },
	{ 103, 128, 151, 255 },
	{ 139, 108, 78, 255 }
};

const rgb_color kCarColours[6] = {
	{ 190, 57, 48, 255 },
	{ 67, 116, 190, 255 },
	{ 218, 218, 205, 255 },
	{ 220, 173, 53, 255 },
	{ 62, 153, 138, 255 },
	{ 105, 108, 116, 255 }
};

const rgb_color kTankHull = { 74, 88, 54, 255 };
const rgb_color kTankTrack = { 38, 43, 31, 255 };
const rgb_color kTankTurret = { 93, 108, 65, 255 };
const rgb_color kTankBarrel = { 55, 62, 42, 255 };

const rgb_color kMonsterBody = { 48, 107, 58, 255 };
const rgb_color kMonsterDark = { 30, 72, 39, 255 };
const rgb_color kMonsterLight = { 72, 137, 74, 255 };
const rgb_color kMonsterDorsal = { 154, 196, 108, 255 };
const rgb_color kMonsterClaw = { 222, 214, 170, 255 };
const rgb_color kMonsterEye = { 255, 214, 92, 255 };
const rgb_color kFireRed = { 201, 51, 32, 255 };
const rgb_color kFireOrange = { 244, 124, 32, 255 };
const rgb_color kFireYellow = { 255, 205, 73, 255 };
const rgb_color kFireWhite = { 255, 246, 199, 255 };
const rgb_color kBreathDeep = { 20, 62, 168, 255 };
const rgb_color kBreathBlue = { 46, 124, 238, 255 };
const rgb_color kBreathCyan = { 108, 212, 255, 255 };
const rgb_color kBreathWhite = { 228, 249, 255, 255 };
const rgb_color kSmoke = { 92, 91, 88, 255 };

const rgb_color kNightKerb = { 57, 64, 75, 255 };
const rgb_color kDayKerb = { 178, 180, 173, 255 };
const rgb_color kNightCrosswalk = { 158, 154, 133, 255 };
const rgb_color kDayCrosswalk = { 234, 229, 212, 255 };
const rgb_color kNightManhole = { 11, 13, 17, 255 };
const rgb_color kDayManhole = { 63, 67, 71, 255 };


bool
same_colour(const rgb_color& first, const rgb_color& second)
{
	return first.red == second.red && first.green == second.green
		&& first.blue == second.blue && first.alpha == second.alpha;
}
//---------------------------------------------------------------------------------------------------------------------------------//


rgb_color
mix_colour(const rgb_color& from, const rgb_color& to, float amount)
{
	const float clamped = std::clamp(amount, 0.0f, 1.0f);
	const auto blend = [clamped](uint8_t first, uint8_t second) {
		const float value = static_cast<float>(first)
			+ (static_cast<float>(second) - static_cast<float>(first))
				* clamped;
		return static_cast<uint8_t>(std::clamp(value, 0.0f, 255.0f));
	};
	return rgb_color { blend(from.red, to.red), blend(from.green, to.green),
		blend(from.blue, to.blue), blend(from.alpha, to.alpha) };
}
//---------------------------------------------------------------------------------------------------------------------------------//


rgb_color
lighten_colour(const rgb_color& colour, float amount)
{
	return mix_colour(colour, rgb_color { 255, 255, 255, 255 }, amount);
}
//---------------------------------------------------------------------------------------------------------------------------------//


rgb_color
darken_colour(const rgb_color& colour, float amount)
{
	return mix_colour(colour, rgb_color { 0, 0, 0, 255 }, amount);
}
//---------------------------------------------------------------------------------------------------------------------------------//


uint32_t
mix_hash(uint32_t first, uint32_t second, uint32_t third)
{
	uint32_t hash = first * 73856093u ^ second * 19349663u
		^ third * 83492791u;
	hash ^= hash >> 13;
	hash *= 0x5bd1e995u;
	hash ^= hash >> 15;
	return hash;
}
//---------------------------------------------------------------------------------------------------------------------------------//


rgb_color
cell_colour(const godzillac::Engine& engine, int32_t x, int32_t y,
	bool night)
{
	const godzillac::Cell& cell = engine.CellAt(x, y);
	switch (cell.tile) {
		case godzillac::Tile::kRoad:
			return night ? kNightRoad : kDayRoad;
		case godzillac::Tile::kPavement:
			return night ? kNightPavement : kDayPavement;
		case godzillac::Tile::kGrass:
			return night ? kNightGrass : kDayGrass;
		case godzillac::Tile::kTree:
			return night ? kNightTree : kDayTree;
		case godzillac::Tile::kBuilding:
			return night ? kNightPavement : kDayPavement;
		case godzillac::Tile::kRubble: {
			const int32_t shade = ((cell.shade % 3) + 3) % 3;
			return night ? kNightRubble[shade] : kDayRubble[shade];
		}
		default:
			return night ? kNightRoad : kDayRoad;
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//

}


extern "C" _EXPORT BScreenSaver*
instantiate_screen_saver(BMessage* message, image_id image)
{
	return new(std::nothrow) GodzillaCityScreenSaver(message, image);
}
//---------------------------------------------------------------------------------------------------------------------------------//


GodzillaCityScreenSaver::GodzillaCityScreenSaver(BMessage* message,
	image_id image)
	:
	BScreenSaver(message, image),
	fEngine(static_cast<uint32_t>(system_time())),
	fBuffer(nullptr),
	fBufferView(nullptr),
	fLastUpdate(0),
	fCellSize(1),
	fCityLeft(0.0f),
	fCityTop(0.0f),
	fNextSeed(static_cast<uint32_t>(system_time()) ^ 0x9e3779b9u),
	fRebuildCity(true),
	fPreview(false)
{
	if (message != nullptr) {
		message->FindInt32(kSpeedKey, &fSettings.speed);
		message->FindInt32(kFireKey, &fSettings.fire);
		message->FindInt32(kDensityKey, &fSettings.density);
		message->FindInt32(kPixelSizeKey, &fSettings.pixelSize);
		message->FindBool(kNightKey, &fSettings.night);
		message->FindBool(kMilitaryKey, &fSettings.military);
		message->FindBool(kTrafficKey, &fSettings.traffic);
	}
	_ApplySettings();
}
//---------------------------------------------------------------------------------------------------------------------------------//


GodzillaCityScreenSaver::~GodzillaCityScreenSaver()
{
	delete fBuffer;
}
//---------------------------------------------------------------------------------------------------------------------------------//


status_t
GodzillaCityScreenSaver::SaveState(BMessage* into) const
{
	if (into == nullptr)
		return B_BAD_VALUE;

	status_t status = into->AddInt32(kSpeedKey, fSettings.speed);
	if (status == B_OK)
		status = into->AddInt32(kFireKey, fSettings.fire);
	if (status == B_OK)
		status = into->AddInt32(kDensityKey, fSettings.density);
	if (status == B_OK)
		status = into->AddInt32(kPixelSizeKey, fSettings.pixelSize);
	if (status == B_OK)
		status = into->AddBool(kNightKey, fSettings.night);
	if (status == B_OK)
		status = into->AddBool(kMilitaryKey, fSettings.military);
	if (status == B_OK)
		status = into->AddBool(kTrafficKey, fSettings.traffic);
	return status;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::StartConfig(BView* view)
{
	if (view == nullptr)
		return;

	view->AddChild(new GodzillaCityConfigView(view->Bounds(),
		&fSettings.speed, &fSettings.fire, &fSettings.density,
		&fSettings.pixelSize, &fSettings.night, &fSettings.military,
		&fSettings.traffic, &fRebuildCity));
}
//---------------------------------------------------------------------------------------------------------------------------------//


status_t
GodzillaCityScreenSaver::StartSaver(BView* view, bool preview)
{
	if (view == nullptr)
		return B_BAD_VALUE;

	_ApplySettings();
	fPreview = preview;
	fLastUpdate = 0;
	fRebuildCity = true;
	SetTickSize(kFrameInterval);

	view->SetViewColor(kVoidColour);
	view->SetLowColor(kVoidColour);
	view->FillRect(view->Bounds(), B_SOLID_LOW);
	return B_OK;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::StopSaver()
{
	delete fBuffer;
	fBuffer = nullptr;
	fBufferView = nullptr;
	fLastUpdate = 0;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::Draw(BView* view, int32)
{
	if (view == nullptr)
		return;

	_ApplySettings();
	_ConfigureCity(view->Bounds());
	_UpdateEngine();

	if (!_EnsureBuffer(view->Bounds()))
		return;
	if (!fBuffer->Lock())
		return;

	const BRect bounds = fBuffer->Bounds();
	fBufferView->ConstrainClippingRegion(nullptr);
	_DrawScene(fBufferView, bounds);
	fBufferView->Sync();
	fBuffer->Unlock();

	view->SetDrawingMode(B_OP_COPY);
	view->DrawBitmap(fBuffer, bounds, view->Bounds());
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_ApplySettings()
{
	fSettings.speed = std::clamp(fSettings.speed, 1, 10);
	fSettings.fire = std::clamp(fSettings.fire, 0, 10);
	fSettings.density = std::clamp(fSettings.density, 1, 10);
	fSettings.pixelSize = std::clamp(fSettings.pixelSize, 4, 24);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_ConfigureCity(const BRect& bounds)
{
	const int32_t pixelWidth = std::max(
		static_cast<int32_t>(bounds.Width()) + 1, 1);
	const int32_t pixelHeight = std::max(
		static_cast<int32_t>(bounds.Height()) + 1, 1);
	const int32_t targetPixelSize = fPreview
		? std::max(3, fSettings.pixelSize / 2) : fSettings.pixelSize;
	const int32_t columns = std::clamp(pixelWidth / targetPixelSize, 24, 320);
	const int32_t rows = std::clamp(pixelHeight / targetPixelSize, 24, 200);

	fCellSize = std::max(2, std::min(pixelWidth / columns,
		pixelHeight / rows));
	fCityLeft = bounds.left
		+ (pixelWidth - columns * fCellSize) / 2.0f;
	fCityTop = bounds.top
		+ (pixelHeight - rows * fCellSize) / 2.0f;

	if (fRebuildCity || fEngine.Columns() != columns
		|| fEngine.Rows() != rows) {
		fEngine.Generate(columns, rows, fSettings, fNextSeed++);
		fRebuildCity = false;
	} else {
		fEngine.SetSettings(fSettings);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_UpdateEngine()
{
	const bigtime_t now = system_time();
	double delta = 0.0;
	if (fLastUpdate > 0)
		delta = static_cast<double>(now - fLastUpdate) / 1000000.0;
	fLastUpdate = now;
	fEngine.Update(delta);
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool
GodzillaCityScreenSaver::_EnsureBuffer(const BRect& bounds)
{
	const BRect bitmapBounds(0.0f, 0.0f, bounds.Width(), bounds.Height());
	if (fBuffer != nullptr && fBuffer->Bounds() == bitmapBounds)
		return true;

	delete fBuffer;
	fBuffer = new(std::nothrow) BBitmap(bitmapBounds, B_BITMAP_ACCEPTS_VIEWS,
		B_RGBA32);
	fBufferView = nullptr;
	if (fBuffer == nullptr || fBuffer->InitCheck() != B_OK) {
		delete fBuffer;
		fBuffer = nullptr;
		return false;
	}

	fBufferView = new(std::nothrow) BView(bitmapBounds, "Godzilla City buffer",
		B_FOLLOW_NONE, B_WILL_DRAW);
	if (fBufferView == nullptr) {
		delete fBuffer;
		fBuffer = nullptr;
		return false;
	}

	if (!fBuffer->Lock()) {
		delete fBufferView;
		fBufferView = nullptr;
		delete fBuffer;
		fBuffer = nullptr;
		return false;
	}
	fBuffer->AddChild(fBufferView);
	fBufferView->SetViewColor(B_TRANSPARENT_COLOR);
	fBufferView->SetDrawingMode(B_OP_COPY);
	fBuffer->Unlock();
	return true;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawScene(BView* view, const BRect& bounds)
{
	view->SetDrawingMode(B_OP_COPY);
	view->SetHighColor(kVoidColour);
	view->FillRect(bounds);

	_DrawCity(view);
	_DrawRoadDetails(view);
	_DrawStreetLights(view);
	_DrawTreeDetails(view);
	_DrawFacades(view);
	_DrawCars(view);
	_DrawTanks(view);
	_DrawJets(view);
	_DrawFires(view);
	_DrawGodzilla(view);
	_DrawSmoke(view);
	_DrawExplosions(view);
	_DrawShells(view);
}
//---------------------------------------------------------------------------------------------------------------------------------//

void
GodzillaCityScreenSaver::_DrawCity(BView* view)
{
	const int32_t columns = fEngine.Columns();
	const int32_t rows = fEngine.Rows();
	const float cell = static_cast<float>(fCellSize);

	for (int32_t y = 0; y < rows; y++) {
		int32_t runStart = 0;
		rgb_color runColour = cell_colour(fEngine, 0, y, fSettings.night);
		for (int32_t x = 1; x <= columns; x++) {
			const rgb_color colour = x < columns
				? cell_colour(fEngine, x, y, fSettings.night) : runColour;
			if (x == columns || !same_colour(colour, runColour)) {
				const BRect run(
					fCityLeft + runStart * cell,
					fCityTop + y * cell,
					fCityLeft + x * cell - 1.0f,
					fCityTop + (y + 1) * cell - 1.0f);
				view->SetHighColor(runColour);
				view->FillRect(run);
				runStart = x;
				runColour = colour;
			}
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawBuildingShadows(BView* view)
{
	const float cell = static_cast<float>(fCellSize);

	view->SetDrawingMode(B_OP_ALPHA);
	for (const godzillac::Building& building : fEngine.Buildings()) {
		if (building.destroyed)
			continue;
		const uint32_t hash = mix_hash(
			static_cast<uint32_t>(building.x),
			static_cast<uint32_t>(building.y),
			static_cast<uint32_t>(building.shade + 31));
		const float height = 0.22f + static_cast<float>(hash % 4) * 0.07f;
		const float offset = std::max(1.0f, cell * height);

		const float left = fCityLeft + building.x * cell;
		const float top = fCityTop + building.y * cell;
		const float right = left + building.width * cell - 1.0f;
		const float bottom = top + building.height * cell - 1.0f;

		view->SetHighColor(0, 0, 0, fSettings.night ? 104 : 60);
		// Taller-looking buildings cast longer south-eastern shadows.
		view->FillRect(BRect(right + 1.0f, top + offset, right + offset,
			bottom + offset));
		view->FillRect(BRect(left + offset, bottom + 1.0f, right + offset,
			bottom + offset));
	}
	view->SetDrawingMode(B_OP_COPY);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawRoadDetails(BView* view)
{
	const int32_t blockWidth = fEngine.BlockWidth();
	const int32_t blockHeight = fEngine.BlockHeight();
	const int32_t roadWidth = fEngine.RoadWidth();
	const int32_t roadHeight = fEngine.RoadHeight();
	const float cell = static_cast<float>(fCellSize);
	const float kerbWidth = std::max(1.0f, std::floor(cell * 0.13f));
	const float gutterWidth = std::max(1.0f, std::floor(cell * 0.10f));
	const float markWidth = std::max(1.0f, std::floor(cell * 0.12f));
	const float stripeWidth = std::max(1.0f, std::floor(cell * 0.11f));

	const rgb_color lane = fSettings.night ? kNightLane : kDayLane;
	const rgb_color kerb = fSettings.night ? kNightKerb : kDayKerb;
	const rgb_color crossing = fSettings.night
		? kNightCrosswalk : kDayCrosswalk;
	const rgb_color manhole = fSettings.night ? kNightManhole : kDayManhole;
	const rgb_color gutter = fSettings.night
		? rgb_color { 10, 13, 19, 255 } : rgb_color { 68, 73, 78, 255 };
	const rgb_color repair = fSettings.night
		? kNightRoadAlt : kDayRoadAlt;

	for (int32_t y = 0; y < fEngine.Rows(); y++) {
		for (int32_t x = 0; x < fEngine.Columns(); x++) {
			if (fEngine.CellAt(x, y).tile != godzillac::Tile::kRoad)
				continue;

			const int32_t localX = x % blockWidth;
			const int32_t localY = y % blockHeight;
			const bool verticalRoad = localX < roadWidth;
			const bool horizontalRoad = localY < roadHeight;

			const float left = fCityLeft + x * cell;
			const float top = fCityTop + y * cell;
			const float right = left + cell - 1.0f;
			const float bottom = top + cell - 1.0f;
			const uint32_t hash = mix_hash(x, y, 11);

			if ((hash % 43u) == 0) {
				const float patchWidth = std::max(2.0f, cell * 0.42f);
				const float patchHeight = std::max(1.0f, cell * 0.22f);
				view->SetHighColor(repair);
				view->FillRect(BRect(left + cell * 0.18f,
					top + cell * 0.56f, left + cell * 0.18f + patchWidth,
					top + cell * 0.56f + patchHeight));
			}

			if (verticalRoad && horizontalRoad) {
				if (localX == roadWidth / 2 && localY == roadHeight / 2
					&& (hash % 5u) == 0) {
					const float radius = std::max(1.0f, cell * 0.22f);
					view->SetHighColor(manhole);
					view->FillEllipse(BRect(left + cell * 0.5f - radius,
						top + cell * 0.5f - radius,
						left + cell * 0.5f + radius,
						top + cell * 0.5f + radius));
				}
				continue;
			}

			if (verticalRoad) {
				const int32_t approach = localY - roadHeight;
				const bool onCrossing = approach == 0
					&& (mix_hash(x / blockWidth, y / blockHeight, 29) % 4u)
						== 0;
				if (localX == 0) {
					const float roadLeft = left;
					const float roadRight = left + roadWidth * cell - 1.0f;
					if (onCrossing) {
						view->SetHighColor(crossing);
						for (int32_t stripe = 0; stripe < 4; stripe++) {
							const float stripeTop = top + cell * 0.12f
								+ stripe * cell * 0.22f;
							view->FillRect(BRect(roadLeft + kerbWidth * 2.0f,
								stripeTop, roadRight - kerbWidth * 2.0f,
								stripeTop + stripeWidth - 1.0f));
						}
					} else if ((y % 7) < 4) {
						const float centre = roadLeft
							+ roadWidth * cell * 0.5f;
						view->SetHighColor(lane);
						view->FillRect(BRect(centre - markWidth * 0.5f, top,
							centre + markWidth * 0.5f - 1.0f, bottom));
					}
				}

				if (localX == 0 || localX == roadWidth - 1) {
					view->SetHighColor(gutter);
					const float gutterLeft = localX == 0
						? left + kerbWidth
						: right - kerbWidth - gutterWidth + 1.0f;
					view->FillRect(BRect(gutterLeft, top,
						gutterLeft + gutterWidth - 1.0f, bottom));
					view->SetHighColor(kerb);
					const float kerbLeft = localX == 0 ? left
						: right - kerbWidth + 1.0f;
					view->FillRect(BRect(kerbLeft, top,
						kerbLeft + kerbWidth - 1.0f, bottom));
				}
				if (!onCrossing && (hash % 173u) == 0) {
					view->SetHighColor(manhole);
					const float radius = std::max(1.0f, cell * 0.26f);
					const float manholeX = left + cell * 0.5f;
					const float manholeY = top + cell * 0.5f;
					view->FillEllipse(BRect(manholeX - radius,
						manholeY - radius, manholeX + radius,
						manholeY + radius));
				}
			} else {
				const int32_t approach = localX - roadWidth;
				const bool onCrossing = approach == 0
					&& (mix_hash(x / blockWidth, y / blockHeight, 31) % 4u)
						== 0;
				if (localY == 0) {
					const float roadTop = top;
					const float roadBottom = top + roadHeight * cell - 1.0f;
					if (onCrossing) {
						view->SetHighColor(crossing);
						for (int32_t stripe = 0; stripe < 4; stripe++) {
							const float stripeLeft = left + cell * 0.12f
								+ stripe * cell * 0.22f;
							view->FillRect(BRect(stripeLeft,
								roadTop + kerbWidth * 2.0f,
								stripeLeft + stripeWidth - 1.0f,
								roadBottom - kerbWidth * 2.0f));
						}
					} else if ((x % 7) < 4) {
						const float centre = roadTop
							+ roadHeight * cell * 0.5f;
						view->SetHighColor(lane);
						view->FillRect(BRect(left, centre - markWidth * 0.5f,
							right, centre + markWidth * 0.5f - 1.0f));
					}
				}

				if (localY == 0 || localY == roadHeight - 1) {
					view->SetHighColor(gutter);
					const float gutterTop = localY == 0
						? top + kerbWidth
						: bottom - kerbWidth - gutterWidth + 1.0f;
					view->FillRect(BRect(left, gutterTop, right,
						gutterTop + gutterWidth - 1.0f));
					view->SetHighColor(kerb);
					const float kerbTop = localY == 0 ? top
						: bottom - kerbWidth + 1.0f;
					view->FillRect(BRect(left, kerbTop, right,
						kerbTop + kerbWidth - 1.0f));
				}
				if (!onCrossing && (hash % 173u) == 0) {
					view->SetHighColor(manhole);
					const float radius = std::max(1.0f, cell * 0.26f);
					const float manholeX = left + cell * 0.5f;
					const float manholeY = top + cell * 0.5f;
					view->FillEllipse(BRect(manholeX - radius,
						manholeY - radius, manholeX + radius,
						manholeY + radius));
				}
			}
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawStreetLights(BView* view)
{
	if (!fSettings.night)
		return;

	const float cell = static_cast<float>(fCellSize);
	view->SetDrawingMode(B_OP_ALPHA);
	for (int32_t top = 0; top < fEngine.Rows();
		top += fEngine.BlockHeight()) {
		for (int32_t left = 0; left < fEngine.Columns();
			left += fEngine.BlockWidth()) {
			const int32_t x = left + fEngine.RoadWidth();
			const int32_t y = top + fEngine.RoadHeight();
			if (!fEngine.IsInside(x, y))
				continue;
			if (fEngine.CellAt(x, y).tile != godzillac::Tile::kPavement)
				continue;

			const float centreX = fCityLeft + (x + 0.5f) * cell;
			const float centreY = fCityTop + (y + 0.5f) * cell;
			const float radius = std::max(2.0f, cell * 0.75f);
			view->SetHighColor(255, 203, 112, 24);
			view->FillEllipse(BRect(centreX - radius, centreY - radius,
				centreX + radius, centreY + radius));
			view->SetHighColor(120, 93, 48, 120);
			view->FillEllipse(BRect(centreX - radius * 0.4f,
				centreY - radius * 0.4f, centreX + radius * 0.4f,
				centreY + radius * 0.4f));
			view->SetHighColor(kNightStreetLight);
			const float dot = std::max(1.0f, cell * 0.16f);
			view->FillRect(BRect(centreX - dot, centreY - dot,
				centreX + dot, centreY + dot));
		}
	}
	view->SetDrawingMode(B_OP_COPY);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawTreeDetails(BView* view)
{
	const rgb_color shadow = fSettings.night
		? rgb_color { 20, 55, 32, 255 } : rgb_color { 34, 82, 40, 255 };
	const rgb_color highlight = fSettings.night
		? rgb_color { 48, 103, 60, 255 } : rgb_color { 69, 130, 69, 255 };
	const float cell = static_cast<float>(fCellSize);

	for (int32_t y = 0; y < fEngine.Rows(); y++) {
		for (int32_t x = 0; x < fEngine.Columns(); x++) {
			if (fEngine.CellAt(x, y).tile != godzillac::Tile::kTree)
				continue;

			const float centreX = fCityLeft + (x + 0.5f) * cell;
			const float centreY = fCityTop + (y + 0.5f) * cell;
			const float size = std::max(1.0f, cell * 0.62f);
			view->SetHighColor(shadow);
			view->FillRect(BRect(centreX - size * 0.5f,
				centreY - size * 0.5f, centreX + size * 0.5f,
				centreY + size * 0.5f));
			if ((mix_hash(x, y, 3) & 1u) != 0) {
				const float dot = std::max(1.0f, cell * 0.24f);
				view->SetHighColor(highlight);
				view->FillRect(BRect(centreX - size * 0.5f,
					centreY - size * 0.5f, centreX - size * 0.5f + dot,
					centreY - size * 0.5f + dot));
			}
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawFacades(BView* view)
{
	const float cell = static_cast<float>(fCellSize);
	const float lotInset = std::max(1.0f, cell * 0.12f);
	const float sideDepth = std::max(2.0f, cell * 0.22f);
	const float cornice = std::max(1.0f, cell * 0.16f);

	for (const godzillac::Building& building : fEngine.Buildings()) {
		if (building.destroyed || building.capacity <= 0)
			continue;

		const uint32_t hash = mix_hash(
			static_cast<uint32_t>(building.x),
			static_cast<uint32_t>(building.y),
			static_cast<uint32_t>(building.shade + 71));
		const int32_t shade = std::clamp(building.shade, 0, 7);
		const rgb_color base = fSettings.night
			? kNightBuildings[shade] : kDayBuildings[shade];
		const rgb_color light = lighten_colour(base,
			fSettings.night ? 0.24f : 0.31f);
		const rgb_color dark = darken_colour(base,
			fSettings.night ? 0.48f : 0.38f);
		const rgb_color deep = darken_colour(base, 0.66f);

		const float lotLeft = fCityLeft + building.x * cell;
		const float lotTop = fCityTop + building.y * cell;
		const float lotRight = lotLeft + building.width * cell - 1.0f;
		const float lotBottom = lotTop + building.height * cell - 1.0f;
		const float wallLeft = lotLeft + lotInset;
		const float wallRight = lotRight - lotInset;
		const float wallBottom = lotBottom - lotInset;
		const float wallTop = lotTop + lotInset
			+ static_cast<float>(hash % 3u) * cell * 0.06f;
		if (wallRight - wallLeft < cell * 1.2f
			|| wallBottom - wallTop < cell * 1.8f) {
			continue;
		}

		// The map remains top-down, but each lot carries a front-facing
		// building sprite, like an upright game-board piece.
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetHighColor(0, 0, 0, fSettings.night ? 105 : 72);
		view->FillRect(BRect(wallLeft + sideDepth * 1.8f,
			wallTop + sideDepth * 1.8f, wallRight + sideDepth * 1.8f,
			wallBottom + sideDepth * 1.8f));
		view->SetDrawingMode(B_OP_COPY);

		view->SetHighColor(dark);
		view->FillRect(BRect(wallLeft + sideDepth, wallTop + sideDepth,
			wallRight + sideDepth, wallBottom + sideDepth));
		view->SetHighColor(base);
		view->FillRect(BRect(wallLeft, wallTop, wallRight, wallBottom));
		view->SetHighColor(light);
		view->FillRect(BRect(wallLeft, wallTop, wallRight,
			wallTop + cornice));
		view->SetHighColor(deep);
		view->FillRect(BRect(wallRight - sideDepth, wallTop + cornice,
			wallRight, wallBottom));
		view->FillRect(BRect(wallLeft, wallBottom - sideDepth,
			wallRight, wallBottom));

		const uint32_t style = (hash >> 5) % 4u;
		if (style == 0u) {
			const float capLeft = wallLeft + (wallRight - wallLeft) * 0.22f;
			const float capRight = wallRight - (wallRight - wallLeft) * 0.22f;
			const float capHeight = std::max(2.0f, cell * 0.48f);
			view->SetHighColor(dark);
			view->FillRect(BRect(capLeft + sideDepth, wallTop - capHeight
				+ sideDepth, capRight + sideDepth, wallTop + sideDepth));
			view->SetHighColor(base);
			view->FillRect(BRect(capLeft, wallTop - capHeight, capRight,
				wallTop));
			view->SetHighColor(light);
			view->FillRect(BRect(capLeft, wallTop - capHeight, capRight,
				wallTop - capHeight + cornice));
		} else if (style == 1u) {
			view->SetHighColor(dark);
			view->FillTriangle(BPoint(wallLeft, wallTop),
				BPoint((wallLeft + wallRight) * 0.5f,
					wallTop - cell * 0.85f), BPoint(wallRight, wallTop));
			view->SetHighColor(light);
			view->StrokeLine(BPoint(wallLeft, wallTop),
				BPoint((wallLeft + wallRight) * 0.5f,
					wallTop - cell * 0.85f));
		} else if (style == 2u) {
			view->SetHighColor(deep);
			view->FillRect(BRect(wallLeft + cell * 0.24f,
				wallTop + cell * 0.30f, wallRight - cell * 0.24f,
				wallTop + cell * 0.62f));
		} else {
			const float signWidth = std::min((wallRight - wallLeft) * 0.58f,
				cell * 2.6f);
			const float signLeft = (wallLeft + wallRight - signWidth) * 0.5f;
			view->SetHighColor(deep);
			view->FillRect(BRect(signLeft, wallTop - cell * 0.42f,
				signLeft + signWidth, wallTop + cell * 0.08f));
			view->SetHighColor(fSettings.night
				? kNightWindowLit[hash % 3u]
				: rgb_color { 220, 205, 139, 255 });
			view->FillRect(BRect(signLeft + cornice,
				wallTop - cell * 0.42f + cornice,
				signLeft + signWidth - cornice,
				wallTop + cell * 0.08f - cornice));
		}

		const float facadeWidth = wallRight - wallLeft;
		const float groundFloorTop = wallBottom - cell * 1.05f;
		const float upperTop = wallTop + cell * 0.58f;
		const float upperHeight = std::max(cell, groundFloorTop - upperTop);
		int32_t columns = std::clamp(static_cast<int32_t>(
			facadeWidth / (cell * 1.12f)), 3, 7);
		int32_t rows = std::clamp(static_cast<int32_t>(
			upperHeight / (cell * 0.92f)), 2, 6);
		if (style == 2u)
			rows = std::min(rows, 3);
		if (style == 3u && (columns & 1) == 0)
			columns--;
		const float bayWidth = facadeWidth / columns;
		const float windowWidth = std::max(3.0f, bayWidth
			* (style == 0u ? 0.62f : 0.48f));
		const float windowHeight = std::max(3.0f,
			upperHeight / rows * (style == 2u ? 0.48f : 0.38f));

		// A distinct ground floor and structural rhythm make the façades read
		// as different building types instead of repeated window grids.
		view->SetHighColor(darken_colour(base, style == 2u ? 0.22f : 0.12f));
		view->FillRect(BRect(wallLeft + cornice, groundFloorTop,
			wallRight - sideDepth, wallBottom - sideDepth));
		view->SetHighColor(light);
		view->FillRect(BRect(wallLeft + cornice, groundFloorTop,
			wallRight - sideDepth, groundFloorTop + cornice));
		if (style == 0u) {
			view->SetHighColor(darken_colour(base, 0.24f));
			for (int32_t column = 1; column < columns; column++) {
				const float x = wallLeft + column * bayWidth;
				view->FillRect(BRect(x - cornice * 0.45f, upperTop,
					x + cornice * 0.45f, groundFloorTop));
			}
		} else if (style == 3u) {
			view->SetHighColor(lighten_colour(base, 0.15f));
			for (int32_t column = 0; column <= columns; column += 2) {
				const float x = wallLeft + column * bayWidth;
				view->FillRect(BRect(x, upperTop, x + cornice,
					wallBottom - sideDepth));
			}
		}

		const float health = static_cast<float>(building.remaining)
			/ building.capacity;
		for (int32_t row = 0; row < rows; row++) {
			const float y = upperTop + (row + 0.5f) * upperHeight / rows;
			if (style == 1u && (row & 1) != 0) {
				view->SetHighColor(deep);
				view->FillRect(BRect(wallLeft + cell * 0.28f,
					y + windowHeight * 0.70f,
					wallRight - cell * 0.28f,
					y + windowHeight * 0.70f + cornice));
			}
			for (int32_t column = 0; column < columns; column++) {
				const uint32_t windowHash = mix_hash(column, row, hash);
				const float x = wallLeft + (column + 0.5f) * bayWidth;
				if (static_cast<float>(windowHash % 100u) > health * 100.0f) {
					view->SetHighColor(deep);
					view->FillRect(BRect(x - windowWidth * 0.68f,
						y - windowHeight * 0.68f,
						x + windowWidth * 0.68f,
						y + windowHeight * 0.68f));
					continue;
				}
				const bool lit = fSettings.night && (windowHash % 100u) < 62u;
				const rgb_color glass = fSettings.night
					? (lit ? kNightWindowLit[windowHash % 3u] : kNightWindow)
					: kDayWindow;
				view->SetHighColor(deep);
				view->FillRect(BRect(x - windowWidth * 0.62f,
					y - windowHeight * 0.62f,
					x + windowWidth * 0.62f,
					y + windowHeight * 0.62f));
				view->SetHighColor(glass);
				view->FillRect(BRect(x - windowWidth * 0.5f,
					y - windowHeight * 0.5f,
					x + windowWidth * 0.5f,
					y + windowHeight * 0.5f));
			}
		}

		const float doorWidth = std::max(4.0f, cell
			* (style == 2u ? 1.10f : 0.62f));
		const float doorHeight = std::max(5.0f, cell
			* (style == 2u ? 0.82f : 0.76f));
		const float doorX = (wallLeft + wallRight) * 0.5f;
		if (style == 0u || style == 3u) {
			const float shopWidth = std::max(cell * 0.85f,
				(facadeWidth - doorWidth) * 0.28f);
			const rgb_color shopGlass = fSettings.night
				? rgb_color { 45, 82, 101, 255 }
				: rgb_color { 91, 132, 146, 255 };
			view->SetHighColor(deep);
			view->FillRect(BRect(wallLeft + cell * 0.34f,
				groundFloorTop + cell * 0.20f,
				wallLeft + cell * 0.34f + shopWidth,
				wallBottom - sideDepth - cornice));
			view->FillRect(BRect(wallRight - sideDepth - cell * 0.34f
				- shopWidth, groundFloorTop + cell * 0.20f,
				wallRight - sideDepth - cell * 0.34f,
				wallBottom - sideDepth - cornice));
			view->SetHighColor(shopGlass);
			view->FillRect(BRect(wallLeft + cell * 0.34f + cornice,
				groundFloorTop + cell * 0.20f + cornice,
				wallLeft + cell * 0.34f + shopWidth - cornice,
				wallBottom - sideDepth - cornice * 2.0f));
			view->FillRect(BRect(wallRight - sideDepth - cell * 0.34f
				- shopWidth + cornice,
				groundFloorTop + cell * 0.20f + cornice,
				wallRight - sideDepth - cell * 0.34f - cornice,
				wallBottom - sideDepth - cornice * 2.0f));
		}
		view->SetHighColor(deep);
		view->FillRect(BRect(doorX - doorWidth * 0.62f,
			wallBottom - doorHeight, doorX + doorWidth * 0.62f,
			wallBottom));
		view->SetHighColor(fSettings.night
			? rgb_color { 43, 60, 71, 255 }
			: rgb_color { 76, 94, 103, 255 });
		view->FillRect(BRect(doorX - doorWidth * 0.5f,
			wallBottom - doorHeight + cornice,
			doorX + doorWidth * 0.5f, wallBottom));
		view->SetHighColor(light);
		const float handle = std::max(1.0f, cell * 0.06f);
		view->FillRect(BRect(doorX + doorWidth * 0.24f,
			wallBottom - doorHeight * 0.48f,
			doorX + doorWidth * 0.24f + handle,
			wallBottom - doorHeight * 0.48f + handle));
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawWindows(BView* view)
{
	const std::vector<godzillac::Building>& buildings = fEngine.Buildings();
	const float cell = static_cast<float>(fCellSize);
	const float windowLength = std::max(1.0f, std::floor(cell * 0.34f));
	const float windowDepth = std::max(1.0f, std::floor(cell * 0.13f));
	const float edgeInset = std::max(1.0f, std::floor(cell * 0.12f));
	const rgb_color frameColour = fSettings.night
		? rgb_color { 20, 27, 36, 255 } : rgb_color { 91, 88, 82, 255 };

	for (std::size_t index = 0; index < buildings.size(); index++) {
		const godzillac::Building& building = buildings[index];
		if (building.destroyed)
			continue;

		const auto owned = [this, index](int32_t x, int32_t y) {
			if (!fEngine.IsInside(x, y))
				return false;
			const godzillac::Cell& cellData = fEngine.CellAt(x, y);
			return cellData.tile == godzillac::Tile::kBuilding
				&& cellData.building == static_cast<int32_t>(index);
		};

		for (int32_t y = building.y;
			y < building.y + building.height; y++) {
			for (int32_t x = building.x;
				x < building.x + building.width; x++) {
				const godzillac::Cell& cellData = fEngine.CellAt(x, y);
				if (cellData.tile != godzillac::Tile::kBuilding
					|| cellData.building != static_cast<int32_t>(index)) {
					continue;
				}

				const uint32_t hash = mix_hash(
					static_cast<uint32_t>(x), static_cast<uint32_t>(y),
					static_cast<uint32_t>(building.shade + 1));
				const bool lit = fSettings.night && (hash % 100) < 58;
				rgb_color colour = kDayWindow;
				if (fSettings.night) {
					colour = lit ? kNightWindowLit[hash % 3] : kNightWindow;
				}

				const float left = fCityLeft + x * cell;
				const float top = fCityTop + y * cell;
				if (!owned(x, y + 1) && ((x - building.x) & 1) == 0) {
					const float windowLeft = left
						+ (cell - windowLength) * 0.5f;
					const float windowTop = top + cell - edgeInset
						- windowDepth;
					view->SetHighColor(frameColour);
					view->FillRect(BRect(windowLeft - 1.0f,
						windowTop - 1.0f, windowLeft + windowLength,
						windowTop + windowDepth));
					view->SetHighColor(colour);
					view->FillRect(BRect(windowLeft, windowTop,
						windowLeft + windowLength - 1.0f,
						windowTop + windowDepth - 1.0f));
				}
				if (!owned(x + 1, y) && ((y - building.y) & 1) == 0) {
					const float windowLeft = left + cell - edgeInset
						- windowDepth;
					const float windowTop = top
						+ (cell - windowLength) * 0.5f;
					view->SetHighColor(frameColour);
					view->FillRect(BRect(windowLeft - 1.0f,
						windowTop - 1.0f, windowLeft + windowDepth,
						windowTop + windowLength));
					view->SetHighColor(colour);
					view->FillRect(BRect(windowLeft, windowTop,
						windowLeft + windowDepth - 1.0f,
						windowTop + windowLength - 1.0f));
				}
			}
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawBuildingDetails(BView* view)
{
	const std::vector<godzillac::Building>& buildings = fEngine.Buildings();
	const float cell = static_cast<float>(fCellSize);
	const float edge = std::max(1.0f, std::floor(cell * 0.13f));
	const float rim = std::max(1.0f, std::floor(cell * 0.07f));

	for (std::size_t index = 0; index < buildings.size(); index++) {
		const godzillac::Building& building = buildings[index];
		if (building.destroyed)
			continue;

		const int32_t shade = std::clamp(building.shade, 0, 7);
		const rgb_color base = fSettings.night
			? kNightBuildings[shade] : kDayBuildings[shade];
		const rgb_color light = fSettings.night
			? lighten_colour(base, 0.30f) : lighten_colour(base, 0.24f);
		const rgb_color dark = fSettings.night
			? darken_colour(base, 0.40f) : darken_colour(base, 0.34f);
		const rgb_color deeper = fSettings.night
			? darken_colour(base, 0.62f) : darken_colour(base, 0.55f);
		const uint32_t buildingHash = mix_hash(
			static_cast<uint32_t>(building.x),
			static_cast<uint32_t>(building.y),
			static_cast<uint32_t>(building.shade + 17));

		const auto owned = [this, index](int32_t x, int32_t y) {
			if (!fEngine.IsInside(x, y))
				return false;
			const godzillac::Cell& cellData = fEngine.CellAt(x, y);
			return cellData.tile == godzillac::Tile::kBuilding
				&& cellData.building == static_cast<int32_t>(index);
		};

		if (building.remaining == building.width * building.height
			&& building.width >= 4 && building.height >= 4 && cell >= 5.0f) {
			// A raised, set-back roof plane gives larger buildings a readable
			// height and silhouette instead of one uniformly flat rectangle.
			const float buildingLeft = fCityLeft + building.x * cell;
			const float buildingTop = fCityTop + building.y * cell;
			const float buildingRight = buildingLeft + building.width * cell
				- 1.0f;
			const float buildingBottom = buildingTop + building.height * cell
				- 1.0f;
			const float insetX = cell * (0.55f
				+ static_cast<float>(buildingHash & 1u) * 0.22f);
			const float insetY = cell * (0.55f
				+ static_cast<float>((buildingHash >> 1) & 1u) * 0.22f);
			float tierLeft = buildingLeft + insetX;
			float tierTop = buildingTop + insetY;
			float tierRight = buildingRight - insetX;
			float tierBottom = buildingBottom - insetY;
			if ((buildingHash & 4u) != 0)
				tierRight -= cell * 0.65f;
			if ((buildingHash & 8u) != 0)
				tierBottom -= cell * 0.65f;

			if (tierRight - tierLeft >= cell * 1.4f
				&& tierBottom - tierTop >= cell * 1.4f) {
				const float rise = std::max(1.0f, cell * 0.22f);
				view->SetHighColor(deeper);
				view->FillRect(BRect(tierLeft + rise, tierTop + rise,
					tierRight + rise, tierBottom + rise));
				view->SetHighColor(darken_colour(base, 0.12f));
				view->FillRect(BRect(tierLeft, tierTop, tierRight,
					tierBottom));
				view->SetHighColor(light);
				view->FillRect(BRect(tierLeft, tierTop, tierRight,
					tierTop + rim - 1.0f));
				view->FillRect(BRect(tierLeft, tierTop, tierLeft + rim - 1.0f,
					tierBottom));
				view->SetHighColor(dark);
				view->FillRect(BRect(tierLeft, tierBottom - edge + 1.0f,
					tierRight, tierBottom));
				view->FillRect(BRect(tierRight - edge + 1.0f, tierTop,
					tierRight, tierBottom));
			}
		}

		for (int32_t y = building.y; y < building.y + building.height; y++) {
			for (int32_t x = building.x;
				x < building.x + building.width; x++) {
				if (!owned(x, y))
					continue;

				const float left = fCityLeft + x * cell;
				const float top = fCityTop + y * cell;
				const float right = left + cell - 1.0f;
				const float bottom = top + cell - 1.0f;

				if (!owned(x, y - 1)) {
					view->SetHighColor(light);
					view->FillRect(BRect(left, top, right,
						top + rim - 1.0f));
				}
				if (!owned(x, y + 1)) {
					view->SetHighColor(dark);
					view->FillRect(BRect(left, bottom - edge + 1.0f,
						right, bottom));
				}
				if (!owned(x - 1, y)) {
					view->SetHighColor(light);
					view->FillRect(BRect(left, top, left + rim - 1.0f,
						bottom));
				}
				if (!owned(x + 1, y)) {
					view->SetHighColor(dark);
					view->FillRect(BRect(right - edge + 1.0f, top, right,
						bottom));
				}
			}
		}

		if (cell >= 5.0f && building.width >= 2 && building.height >= 2) {
			// Parapet pillars anchor each surviving corner of the roof.
			const float cap = std::max(2.0f, std::floor(cell * 0.30f));
			const float pin = std::max(1.0f, std::floor(cap * 0.38f));
			const auto drawCap = [&](int32_t cornerX, int32_t cornerY,
				bool flipX, bool flipY) {
				if (!owned(cornerX, cornerY))
					return;

				const float left = fCityLeft + cornerX * cell;
				const float top = fCityTop + cornerY * cell;
				const float capX = flipX ? left + cell - cap : left;
				const float capY = flipY ? top + cell - cap : top;
				view->SetHighColor(light);
				view->FillRect(BRect(capX, capY, capX + cap - 1.0f,
					capY + cap - 1.0f));
				view->SetHighColor(dark);
				const float inset = (cap - pin) * 0.5f;
				view->FillRect(BRect(capX + inset, capY + inset,
					capX + inset + pin - 1.0f,
					capY + inset + pin - 1.0f));
			};
			drawCap(building.x, building.y, false, false);
			drawCap(building.x + building.width - 1, building.y, true,
				false);
			drawCap(building.x, building.y + building.height - 1, false,
				true);
			drawCap(building.x + building.width - 1,
				building.y + building.height - 1, true, true);
		}

		if (building.width < 3 || building.height < 3 || cell < 6.0f)
			continue;

		const uint32_t hash = buildingHash;
		const int32_t interiorWidth = building.width - 2;
		const int32_t interiorHeight = building.height - 2;
		const int32_t roofX = building.x + 1
			+ static_cast<int32_t>(hash
				% static_cast<uint32_t>(interiorWidth));
		const int32_t roofY = building.y + 1
			+ static_cast<int32_t>((hash >> 8)
				% static_cast<uint32_t>(interiorHeight));
		if (!owned(roofX, roofY))
			continue;

		const float centreX = fCityLeft + (roofX + 0.5f) * cell;
		const float centreY = fCityTop + (roofY + 0.5f) * cell;
		const float unit = cell * 0.38f;
		const float shift = std::max(1.0f, cell * 0.06f);
		const rgb_color glass = fSettings.night
			? rgb_color { 43, 72, 94, 255 } : rgb_color { 126, 158, 172, 255 };

		switch (hash % 4) {
			case 0: {
				// Air-conditioning plant with a louvred face.
				const float halfWidth = unit;
				const float halfHeight = unit * 0.62f;
				view->SetHighColor(deeper);
				view->FillRect(BRect(centreX - halfWidth + shift,
					centreY - halfHeight + shift,
					centreX + halfWidth + shift,
					centreY + halfHeight + shift));
				view->SetHighColor(dark);
				view->FillRect(BRect(centreX - halfWidth,
					centreY - halfHeight, centreX + halfWidth,
					centreY + halfHeight));
				view->SetHighColor(light);
				view->FillRect(BRect(centreX - halfWidth + rim,
					centreY - halfHeight + rim,
					centreX + halfWidth - rim,
					centreY - halfHeight + rim * 2.0f));
				view->SetHighColor(deeper);
				const float slit = std::max(1.0f, cell * 0.05f);
				for (int32_t row = -1; row <= 1; row++) {
					const float y = centreY + row * unit * 0.30f;
					view->FillRect(BRect(centreX - halfWidth + cell * 0.10f,
						y, centreX + halfWidth - cell * 0.10f,
						y + slit - 1.0f));
				}
				break;
			}
			case 1: {
				// Stairwell housing with a dark access door.
				const float half = unit * 0.92f;
				view->SetHighColor(deeper);
				view->FillRect(BRect(centreX - half + shift,
					centreY - half + shift, centreX + half + shift,
					centreY + half + shift));
				view->SetHighColor(base);
				view->FillRect(BRect(centreX - half, centreY - half,
					centreX + half, centreY + half));
				view->SetHighColor(light);
				view->FillRect(BRect(centreX - half + rim, centreY - half
					+ rim, centreX + half - rim, centreY - half + rim * 2.0f));
				view->SetHighColor(deeper);
				view->FillRect(BRect(centreX - half * 0.42f,
					centreY + half * 0.10f, centreX + half * 0.42f,
					centreY + half - rim));
				break;
			}
			case 2: {
				// Framed skylight with a glazed centre.
				const float halfWidth = unit * 1.06f;
				const float halfHeight = unit * 0.68f;
				view->SetHighColor(deeper);
				view->FillRect(BRect(centreX - halfWidth + shift,
					centreY - halfHeight + shift,
					centreX + halfWidth + shift,
					centreY + halfHeight + shift));
				view->SetHighColor(dark);
				view->FillRect(BRect(centreX - halfWidth,
					centreY - halfHeight, centreX + halfWidth,
					centreY + halfHeight));
				view->SetHighColor(glass);
				view->FillRect(BRect(centreX - halfWidth + rim,
					centreY - halfHeight + rim,
					centreX + halfWidth - rim,
					centreY + halfHeight - rim));
				view->SetHighColor(light);
				view->FillRect(BRect(centreX - halfWidth + rim * 2.0f,
					centreY - halfHeight + rim * 2.0f,
					centreX - halfWidth + rim * 2.0f
						+ std::max(1.0f, cell * 0.10f),
					centreY - halfHeight + rim * 2.0f
						+ std::max(1.0f, cell * 0.10f)));
				view->SetHighColor(dark);
				view->FillRect(BRect(centreX - rim * 0.5f,
					centreY - halfHeight + rim, centreX + rim * 0.5f,
					centreY + halfHeight - rim));
				break;
			}
			default: {
				// Cylindrical water tank seen from above.
				const float radius = unit * 0.86f;
				view->SetHighColor(deeper);
				view->FillEllipse(BRect(centreX - radius + shift,
					centreY - radius + shift, centreX + radius + shift,
					centreY + radius + shift));
				view->SetHighColor(dark);
				view->FillEllipse(BRect(centreX - radius,
					centreY - radius, centreX + radius,
					centreY + radius));
				view->SetHighColor(base);
				view->FillEllipse(BRect(centreX - radius + rim,
					centreY - radius + rim, centreX + radius - rim,
					centreY + radius - rim));
				view->SetHighColor(light);
				view->FillEllipse(BRect(centreX - radius * 0.42f,
					centreY - radius * 0.62f, centreX + radius * 0.02f,
					centreY - radius * 0.18f));
				break;
			}
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawCars(BView* view)
{
	const float cell = static_cast<float>(fCellSize);
	const rgb_color tyre = { 22, 24, 28, 255 };
	const rgb_color headlight = { 255, 240, 188, 255 };
	const rgb_color taillight = { 198, 52, 44, 255 };
	const rgb_color bumper = fSettings.night
		? rgb_color { 34, 36, 41, 255 } : rgb_color { 72, 74, 78, 255 };
	const rgb_color glass = fSettings.night
		? rgb_color { 33, 50, 68, 255 } : rgb_color { 88, 112, 128, 255 };
	const rgb_color glassGlint = fSettings.night
		? rgb_color { 88, 118, 140, 255 } : rgb_color { 154, 182, 196, 255 };

	for (const godzillac::Car& car : fEngine.Cars()) {
		const float centreX = fCityLeft + static_cast<float>(car.x) * cell;
		const float centreY = fCityTop + static_cast<float>(car.y) * cell;
		const float halfLength = cell * 0.86f;
		const float halfWidth = cell * 0.40f;
		const rgb_color body = kCarColours[
			static_cast<std::size_t>(car.shade) % 6];
		const rgb_color bodyLight = lighten_colour(body, 0.22f);
		const rgb_color bodyDark = darken_colour(body, 0.48f);

		// Cars always travel along an axis, so map a forward/side local space
		// onto the screen to keep every part crisp and axis aligned.
		const float forward = static_cast<float>(car.direction);
		const float forwardX = car.horizontal ? forward : 0.0f;
		const float forwardY = car.horizontal ? 0.0f : forward;
		const float sideX = car.horizontal ? 0.0f : -forward;
		const float sideY = car.horizontal ? forward : 0.0f;

		const auto fillLocal = [&](float forwardFrom, float forwardTo,
			float sideFrom, float sideTo, const rgb_color& colour) {
			const float x0 = centreX + forwardX * forwardFrom
				+ sideX * sideFrom;
			const float y0 = centreY + forwardY * forwardFrom
				+ sideY * sideFrom;
			const float x1 = centreX + forwardX * forwardTo
				+ sideX * sideTo;
			const float y1 = centreY + forwardY * forwardTo
				+ sideY * sideTo;
			view->SetHighColor(colour);
			view->FillRect(BRect(std::min(x0, x1), std::min(y0, y1),
				std::max(x0, x1), std::max(y0, y1)));
		};

		const float extentX = car.horizontal ? halfLength : halfWidth;
		const float extentY = car.horizontal ? halfWidth : halfLength;
		const float shadow = std::max(1.0f, cell * 0.08f);
		view->SetHighColor(8, 10, 14, 255);
		view->FillRect(BRect(centreX - extentX + shadow,
			centreY - extentY + shadow, centreX + extentX + shadow,
			centreY + extentY + shadow));

		const float wheelForward = halfLength * 0.56f;
		const float wheelHalfLength = cell * 0.13f;
		const float wheelInner = halfWidth * 0.86f;
		const float wheelOuter = halfWidth * 1.28f;
		fillLocal(wheelForward - wheelHalfLength,
			wheelForward + wheelHalfLength, wheelInner, wheelOuter, tyre);
		fillLocal(wheelForward - wheelHalfLength,
			wheelForward + wheelHalfLength, -wheelOuter, -wheelInner, tyre);
		fillLocal(-wheelForward - wheelHalfLength,
			-wheelForward + wheelHalfLength, wheelInner, wheelOuter, tyre);
		fillLocal(-wheelForward - wheelHalfLength,
			-wheelForward + wheelHalfLength, -wheelOuter, -wheelInner, tyre);

		fillLocal(-halfLength + cell * 0.05f, halfLength - cell * 0.05f,
			-halfWidth, halfWidth, body);
		fillLocal(-halfLength, -halfLength + cell * 0.10f,
			-halfWidth * 0.92f, halfWidth * 0.92f, bumper);
		fillLocal(halfLength - cell * 0.10f, halfLength,
			-halfWidth * 0.92f, halfWidth * 0.92f, bumper);
		fillLocal(cell * 0.30f, halfLength - cell * 0.14f,
			-halfWidth * 0.86f, halfWidth * 0.86f, bodyLight);
		fillLocal(-halfLength + cell * 0.14f, -cell * 0.34f,
			-halfWidth * 0.86f, halfWidth * 0.86f, bodyDark);

		fillLocal(-cell * 0.34f, cell * 0.28f,
			-halfWidth * 0.82f, halfWidth * 0.82f, body);
		fillLocal(-cell * 0.30f, cell * 0.10f,
			-halfWidth * 0.70f, -halfWidth * 0.38f, bodyLight);

		fillLocal(cell * 0.26f, cell * 0.38f,
			-halfWidth * 0.78f, halfWidth * 0.78f, glass);
		fillLocal(cell * 0.29f, cell * 0.34f,
			-halfWidth * 0.62f, -halfWidth * 0.10f, glassGlint);
		fillLocal(-cell * 0.42f, -cell * 0.32f,
			-halfWidth * 0.78f, halfWidth * 0.78f, glass);
		fillLocal(-cell * 0.26f, cell * 0.18f,
			halfWidth * 0.72f, halfWidth * 0.94f, glass);
		fillLocal(-cell * 0.26f, cell * 0.18f,
			-halfWidth * 0.94f, -halfWidth * 0.72f, glass);

		fillLocal(cell * 0.20f, cell * 0.28f, halfWidth * 1.02f,
			halfWidth * 1.22f, bodyDark);
		fillLocal(cell * 0.20f, cell * 0.28f, -halfWidth * 1.22f,
			-halfWidth * 1.02f, bodyDark);

		fillLocal(halfLength - cell * 0.11f, halfLength - cell * 0.02f,
			halfWidth * 0.48f, halfWidth * 0.78f, headlight);
		fillLocal(halfLength - cell * 0.11f, halfLength - cell * 0.02f,
			-halfWidth * 0.78f, -halfWidth * 0.48f, headlight);
		fillLocal(-halfLength + cell * 0.02f, -halfLength + cell * 0.09f,
			halfWidth * 0.50f, halfWidth * 0.80f, taillight);
		fillLocal(-halfLength + cell * 0.02f, -halfLength + cell * 0.09f,
			-halfWidth * 0.80f, -halfWidth * 0.50f, taillight);

		if (!fSettings.night)
			continue;

		view->SetDrawingMode(B_OP_ALPHA);
		const float glowLength = cell * 1.15f;
		const float glowWidth = cell * 0.48f;
		BRect glow;
		if (car.horizontal) {
			const float front = centreX + forward * halfLength;
			const float far = front + forward * glowLength;
			glow.Set(std::min(front, far), centreY - glowWidth,
				std::max(front, far), centreY + glowWidth);
		} else {
			const float front = centreY + forward * halfLength;
			const float far = front + forward * glowLength;
			glow.Set(centreX - glowWidth, std::min(front, far),
				centreX + glowWidth, std::max(front, far));
		}
		view->SetHighColor(255, 228, 158, 30);
		view->FillRect(glow);
		view->SetDrawingMode(B_OP_COPY);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawTanks(BView* view)
{
	const float cell = static_cast<float>(fCellSize);
	for (const godzillac::Tank& tank : fEngine.Tanks()) {
		const float centreX = fCityLeft + static_cast<float>(tank.x) * cell;
		const float centreY = fCityTop + static_cast<float>(tank.y) * cell;

		view->PushState();
		view->TranslateBy(centreX + cell * 0.18f, centreY + cell * 0.18f);
		view->RotateBy(static_cast<float>(tank.heading));
		view->SetHighColor(8, 11, 9, 150);
		view->FillRect(BRect(-cell * 1.25f, -cell * 0.96f,
			cell * 1.25f, cell * 0.96f));
		view->PopState();

		view->PushState();
		view->TranslateBy(centreX, centreY);
		view->RotateBy(static_cast<float>(tank.heading));
		view->SetHighColor(kTankTrack);
		view->FillRect(BRect(-cell * 1.22f, -cell * 0.94f,
			cell * 1.22f, -cell * 0.58f));
		view->FillRect(BRect(-cell * 1.22f, cell * 0.58f,
			cell * 1.22f, cell * 0.94f));
		view->SetHighColor(lighten_colour(kTankTrack, 0.22f));
		for (int32_t tread = -2; tread <= 2; tread++) {
			const float x = tread * cell * 0.42f;
			view->FillRect(BRect(x - cell * 0.05f, -cell * 0.92f,
				x + cell * 0.05f, -cell * 0.60f));
			view->FillRect(BRect(x - cell * 0.05f, cell * 0.60f,
				x + cell * 0.05f, cell * 0.92f));
		}
		view->SetHighColor(kTankHull);
		view->FillRect(BRect(-cell * 1.02f, -cell * 0.62f,
			cell * 1.02f, cell * 0.62f));
		view->SetHighColor(lighten_colour(kTankHull, 0.28f));
		view->FillRect(BRect(-cell * 0.84f, -cell * 0.50f,
			cell * 0.70f, -cell * 0.34f));
		view->SetHighColor(darken_colour(kTankHull, 0.42f));
		view->FillRect(BRect(-cell * 0.92f, cell * 0.42f,
			cell * 0.92f, cell * 0.60f));
		view->PopState();

		view->PushState();
		view->TranslateBy(centreX, centreY);
		view->RotateBy(static_cast<float>(tank.turret));
		view->SetHighColor(kTankBarrel);
		view->FillRect(BRect(cell * 0.18f, -cell * 0.13f,
			cell * 2.18f, cell * 0.13f));
		view->FillRect(BRect(cell * 2.05f, -cell * 0.20f,
			cell * 2.28f, cell * 0.20f));
		view->SetHighColor(darken_colour(kTankTurret, 0.38f));
		view->FillEllipse(BRect(-cell * 0.63f, -cell * 0.63f,
			cell * 0.63f, cell * 0.63f));
		view->SetHighColor(kTankTurret);
		view->FillEllipse(BRect(-cell * 0.50f, -cell * 0.50f,
			cell * 0.50f, cell * 0.50f));
		view->SetHighColor(lighten_colour(kTankTurret, 0.32f));
		view->FillEllipse(BRect(-cell * 0.20f, -cell * 0.28f,
			cell * 0.16f, cell * 0.08f));
		view->PopState();
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawJets(BView* view)
{
	const float cell = static_cast<float>(fCellSize);
	const rgb_color body = { 104, 119, 133, 255 };
	const rgb_color bodyLight = { 174, 190, 202, 255 };
	const rgb_color bodyDark = { 48, 60, 72, 255 };
	const rgb_color cockpit = { 35, 75, 105, 255 };
	const rgb_color marking = { 207, 72, 54, 255 };

	for (const godzillac::Jet& jet : fEngine.Jets()) {
		const float centreX = fCityLeft + static_cast<float>(jet.x) * cell;
		const float centreY = fCityTop + static_cast<float>(jet.y) * cell;
		view->PushState();
		view->TranslateBy(centreX + cell * 0.65f, centreY + cell * 0.65f);
		view->RotateBy(static_cast<float>(jet.heading));
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetHighColor(0, 0, 0, 62);
		view->FillEllipse(BRect(-cell * 2.35f, -cell * 1.20f,
			cell * 2.35f, cell * 1.20f));
		view->SetDrawingMode(B_OP_COPY);
		view->PopState();

		view->PushState();
		view->TranslateBy(centreX, centreY);
		view->RotateBy(static_cast<float>(jet.heading));
		// Swept main wings, with the broad roots behind the cockpit.
		view->SetHighColor(body);
		view->FillTriangle(BPoint(cell * 0.42f, -cell * 0.22f),
			BPoint(-cell * 0.52f, -cell * 1.58f),
			BPoint(-cell * 1.12f, -cell * 0.24f));
		view->FillTriangle(BPoint(cell * 0.42f, cell * 0.22f),
			BPoint(-cell * 0.52f, cell * 1.58f),
			BPoint(-cell * 1.12f, cell * 0.24f));

		// Narrow pointed fuselage and tapered rear section.
		view->SetHighColor(bodyDark);
		view->FillTriangle(BPoint(-cell * 2.02f, 0.0f),
			BPoint(-cell * 0.72f, -cell * 0.38f),
			BPoint(-cell * 0.72f, cell * 0.38f));
		view->SetHighColor(body);
		view->FillTriangle(BPoint(cell * 2.35f, 0.0f),
			BPoint(-cell * 0.82f, -cell * 0.40f),
			BPoint(-cell * 0.82f, cell * 0.40f));
		view->SetHighColor(bodyLight);
		view->FillTriangle(BPoint(cell * 2.12f, 0.0f),
			BPoint(-cell * 0.55f, -cell * 0.11f),
			BPoint(-cell * 0.55f, cell * 0.04f));
		view->SetHighColor(cockpit);
		view->FillEllipse(BRect(cell * 0.48f, -cell * 0.25f,
			cell * 1.22f, cell * 0.25f));
		view->SetHighColor(lighten_colour(cockpit, 0.42f));
		view->FillRect(BRect(cell * 0.76f, -cell * 0.18f,
			cell * 1.10f, -cell * 0.06f));

		// Tailplanes and twin fins keep the rear silhouette readable.
		view->SetHighColor(bodyDark);
		view->FillTriangle(BPoint(-cell * 1.18f, -cell * 0.18f),
			BPoint(-cell * 1.55f, -cell * 0.82f),
			BPoint(-cell * 1.76f, -cell * 0.16f));
		view->FillTriangle(BPoint(-cell * 1.18f, cell * 0.18f),
			BPoint(-cell * 1.55f, cell * 0.82f),
			BPoint(-cell * 1.76f, cell * 0.16f));
		view->SetHighColor(marking);
		view->FillRect(BRect(-cell * 0.36f, -cell * 1.14f,
			-cell * 0.16f, -cell * 0.94f));
		view->FillRect(BRect(-cell * 0.36f, cell * 0.94f,
			-cell * 0.16f, cell * 1.14f));

		// Two separate exhausts look less like a single cartoon flame.
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetHighColor(255, 151, 62, 150);
		view->FillTriangle(BPoint(-cell * 1.80f, -cell * 0.24f),
			BPoint(-cell * 2.55f, -cell * 0.18f),
			BPoint(-cell * 1.80f, -cell * 0.08f));
		view->FillTriangle(BPoint(-cell * 1.80f, cell * 0.08f),
			BPoint(-cell * 2.55f, cell * 0.18f),
			BPoint(-cell * 1.80f, cell * 0.24f));
		view->SetDrawingMode(B_OP_COPY);
		view->PopState();
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawGodzilla(BView* view)
{
	const godzillac::Monster& monster = fEngine.MonsterState();
	const float cell = static_cast<float>(fCellSize);
	const float bob = std::sin(monster.walkPhase * 2.0) * cell * 0.08f;
	const float centreX = fCityLeft + static_cast<float>(monster.x) * cell;
	const float centreY = fCityTop + static_cast<float>(monster.y) * cell
		+ bob;
	const auto drawCell = [view, cell](double x, double y,
		const rgb_color& colour, double scale) {
		const float half = static_cast<float>(cell * 0.55 * scale);
		const float px = static_cast<float>(x) * cell;
		const float py = static_cast<float>(y) * cell;
		view->SetHighColor(colour);
		view->FillRect(BRect(px - half, py - half, px + half, py + half));
	};

	view->PushState();
	view->TranslateBy(centreX + cell * 0.45f, centreY + cell * 0.5f);
	view->RotateBy(static_cast<float>(monster.heading));
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetHighColor(0, 0, 0, 95);
	view->FillEllipse(BRect(-cell * 4.4f, -cell * 2.2f,
		cell * 4.4f, cell * 2.2f));
	view->SetDrawingMode(B_OP_COPY);
	view->PopState();

	view->PushState();
	view->TranslateBy(centreX, centreY);
	view->RotateBy(static_cast<float>(monster.heading));

	const double swing = std::sin(monster.walkPhase) * 0.58;
	for (int32_t index = 0; index < 5; index++) {
		const double tailX = -1.8 - index * 0.88;
		const double tailY = std::sin(monster.walkPhase * 0.9
			+ index * 0.55) * 0.62;
		drawCell(tailX, tailY, kMonsterDark, 0.95 - index * 0.12);
	}

	drawCell(1.7 + swing, -2.15, kMonsterDark, 0.92);
	drawCell(1.7 - swing, 2.15, kMonsterDark, 0.92);
	drawCell(-0.2 - swing, -2.15, kMonsterDark, 0.9);
	drawCell(-0.2 + swing, 2.15, kMonsterDark, 0.9);
	drawCell(3.1 - swing * 0.6, -1.95, kMonsterBody, 0.72);
	drawCell(3.1 + swing * 0.6, 1.95, kMonsterBody, 0.72);

	for (int32_t x = -1; x <= 3; x++) {
		for (int32_t y = -1; y <= 1; y++)
			drawCell(x, y, kMonsterBody, 0.96);
	}
	for (int32_t x = 0; x <= 2; x++) {
		drawCell(x, -2.0, kMonsterBody, 0.72);
		drawCell(x, 2.0, kMonsterBody, 0.72);
	}
	for (int32_t y = -1; y <= 1; y++) {
		drawCell(4.0, y, kMonsterLight, 0.92);
		drawCell(4.9, y, kMonsterBody, 0.82);
	}
	drawCell(5.75, 0.0, kMonsterBody, 0.72);

	for (int32_t x = -2; x <= 3; x++)
		drawCell(x, 0.0, kMonsterDorsal, 0.34);

	drawCell(4.65, -1.0, kMonsterEye, 0.26);
	drawCell(4.65, 1.0, kMonsterEye, 0.26);
	drawCell(3.55, -2.3, kMonsterClaw, 0.22);
	drawCell(3.55, 2.3, kMonsterClaw, 0.22);
	drawCell(1.9 + swing, -2.55, kMonsterClaw, 0.22);
	drawCell(1.9 - swing, 2.55, kMonsterClaw, 0.22);

	if (monster.breathTimer > 0.0)
		drawCell(6.4, 0.0, kBreathCyan, 0.42);

	view->PopState();

	if (monster.breathTimer > 0.0)
		_DrawBreath(view, centreX, centreY);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawBreath(BView* view, double screenX,
	double screenY)
{
	const godzillac::Monster& monster = fEngine.MonsterState();
	const float cell = static_cast<float>(fCellSize);
	const double time = fEngine.ElapsedTime();
	const float mouthX = static_cast<float>(screenX
		+ std::cos(monster.heading) * cell * 6.3);
	const float mouthY = static_cast<float>(screenY
		+ std::sin(monster.heading) * cell * 6.3);

	view->PushState();
	view->TranslateBy(mouthX, mouthY);
	view->RotateBy(static_cast<float>(monster.heading));

	// A cool halo helps the blue cone read against the dark city.
	view->SetDrawingMode(B_OP_ALPHA);
	const float haloCentre = cell * 6.0f;
	const float haloLength = cell * 6.8f;
	const float haloWidth = cell * 2.2f;
	view->SetHighColor(kBreathBlue.red, kBreathBlue.green, kBreathBlue.blue,
		fSettings.night ? 34 : 22);
	view->FillEllipse(BRect(haloCentre - haloLength, -haloWidth,
		haloCentre + haloLength, haloWidth));
	view->SetDrawingMode(B_OP_COPY);

	for (int32_t distance = 1; distance <= 13; distance++) {
		const double flicker = 0.72 + 0.28 * std::sin(
			time * 25.0 + distance * 2.3);
		const double width = (0.35 + distance * 0.17) * flicker;
		const double x = cell * distance * 0.92;
		const double length = cell * 0.86;

		view->SetHighColor(kBreathDeep);
		view->FillRect(BRect(static_cast<float>(x - length * 0.5),
			static_cast<float>(-width * cell * 0.5),
			static_cast<float>(x + length * 0.5),
			static_cast<float>(width * cell * 0.5)));
		if (distance <= 10) {
			view->SetHighColor(kBreathBlue);
			const double inner = width * 0.76;
			view->FillRect(BRect(static_cast<float>(x - length * 0.42),
				static_cast<float>(-inner * cell * 0.5),
				static_cast<float>(x + length * 0.42),
				static_cast<float>(inner * cell * 0.5)));
		}
		if (distance <= 7) {
			view->SetHighColor(kBreathCyan);
			const double core = width * 0.48;
			view->FillRect(BRect(static_cast<float>(x - length * 0.32),
				static_cast<float>(-core * cell * 0.5),
				static_cast<float>(x + length * 0.32),
				static_cast<float>(core * cell * 0.5)));
		}
		if (distance <= 4) {
			view->SetHighColor(kBreathWhite);
			const double white = width * 0.24;
			view->FillRect(BRect(static_cast<float>(x - length * 0.22),
				static_cast<float>(-white * cell * 0.5),
				static_cast<float>(x + length * 0.22),
				static_cast<float>(white * cell * 0.5)));
		}
		if (distance > 5 && (distance & 1) == 0) {
			const double spark = std::sin(time * 19.0 + distance * 1.7);
			const float fleck = std::max(1.0f, cell * 0.11f);
			const float sparkX = static_cast<float>(x);
			const float sparkY = static_cast<float>(
				spark * width * cell * 0.72);
			view->SetHighColor(kBreathWhite);
			view->FillRect(BRect(sparkX - fleck, sparkY - fleck,
				sparkX + fleck, sparkY + fleck));
		}
	}
	view->PopState();
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawFires(BView* view)
{
	const float cell = static_cast<float>(fCellSize);
	const double time = fEngine.ElapsedTime();
	const std::vector<godzillac::Fire>& fires = fEngine.Fires();

	for (std::size_t index = 0; index < fires.size(); index++) {
		const godzillac::Fire& fire = fires[index];
		const float centreX = fCityLeft + static_cast<float>(fire.x) * cell;
		const float centreY = fCityTop + static_cast<float>(fire.y) * cell;
		const double life = std::clamp(fire.age / fire.lifetime, 0.0, 1.0);
		const double pulse = 0.62 + 0.38 * std::sin(
			time * 17.0 + fire.x * 2.7 + static_cast<double>(index));
		const float size = std::max(1.0f,
			cell * static_cast<float>((0.95 - life * 0.28) * pulse));

		if (fSettings.night) {
			view->SetDrawingMode(B_OP_ALPHA);
			const float glow = size * 2.4f;
			view->SetHighColor(255, 105, 34, 24);
			view->FillEllipse(BRect(centreX - glow, centreY - glow,
				centreX + glow, centreY + glow));
			view->SetDrawingMode(B_OP_COPY);
		}

		view->SetHighColor(kFireRed);
		view->FillRect(BRect(centreX - size, centreY - size,
			centreX + size, centreY + size));

		const float offset = static_cast<float>(
			std::sin(time * 11.0 + fire.y * 3.1) * cell * 0.18);
		const float inner = std::max(1.0f, size * 0.58f);
		view->SetHighColor(kFireOrange);
		view->FillRect(BRect(centreX - inner + offset,
			centreY - inner - cell * 0.12f,
			centreX + inner + offset, centreY + inner - cell * 0.12f));

		const float core = std::max(1.0f, size * 0.28f);
		view->SetHighColor(kFireYellow);
		view->FillRect(BRect(centreX - core + offset * 1.4f,
			centreY - core - cell * 0.2f,
			centreX + core + offset * 1.4f,
			centreY + core - cell * 0.2f));

		if ((mix_hash(static_cast<uint32_t>(fire.x * 10.0),
			static_cast<uint32_t>(fire.y * 10.0),
			static_cast<uint32_t>(index)) & 3u) == 0) {
			const float spark = std::max(1.0f, cell * 0.14f);
			view->SetHighColor(kFireWhite);
			view->FillRect(BRect(centreX - spark,
				centreY - size - cell * 0.8f, centreX + spark,
				centreY - size - cell * 0.8f + spark * 2.0f));
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawSmoke(BView* view)
{
	const float cell = static_cast<float>(fCellSize);
	const std::vector<godzillac::Smoke>& smokeParticles
		= fEngine.SmokeParticles();

	view->SetDrawingMode(B_OP_ALPHA);
	for (const godzillac::Smoke& smoke : smokeParticles) {
		const double life = std::clamp(smoke.age / smoke.lifetime, 0.0, 1.0);
		const float centreX = fCityLeft + static_cast<float>(smoke.x) * cell;
		const float centreY = fCityTop + static_cast<float>(smoke.y) * cell;
		const float size = std::max(1.0f, cell * static_cast<float>(
			smoke.size * (0.7 + life * 1.6)));
		const uint8 alpha = static_cast<uint8>(
			(1.0 - life) * (fSettings.night ? 95.0 : 70.0));

		view->SetHighColor(kSmoke.red, kSmoke.green, kSmoke.blue, alpha);
		view->FillRect(BRect(centreX - size, centreY - size,
			centreX + size, centreY + size));
		view->SetHighColor(126, 124, 118, static_cast<uint8>(alpha / 2));
		view->FillRect(BRect(centreX - size * 0.55f,
			centreY - size * 0.55f, centreX + size * 0.55f,
			centreY + size * 0.55f));
	}
	view->SetDrawingMode(B_OP_COPY);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawExplosions(BView* view)
{
	const float cell = static_cast<float>(fCellSize);
	const std::vector<godzillac::Explosion>& explosions
		= fEngine.Explosions();

	view->SetDrawingMode(B_OP_ALPHA);
	for (const godzillac::Explosion& explosion : explosions) {
		const double life = std::clamp(explosion.age / explosion.lifetime,
			0.0, 1.0);
		const float centreX = fCityLeft
			+ static_cast<float>(explosion.x) * cell;
		const float centreY = fCityTop
			+ static_cast<float>(explosion.y) * cell;
		const float radius = std::max(1.0f,
			static_cast<float>(explosion.radius * life) * cell);
		const uint8 alpha = static_cast<uint8>((1.0 - life) * 235.0);
		const float pixel = std::max(1.0f,
			cell * static_cast<float>(0.34 * (1.0 - life * 0.45)));

		for (int32_t segment = 0; segment < 10; segment++) {
			const double angle = segment * kPi * 2.0 / 10.0;
			const float x = centreX + static_cast<float>(
				std::cos(angle) * radius);
			const float y = centreY + static_cast<float>(
				std::sin(angle) * radius);
			const rgb_color colour = (segment & 1) != 0
				? kFireYellow : kFireOrange;
			view->SetHighColor(colour.red, colour.green, colour.blue, alpha);
			view->FillRect(BRect(x - pixel, y - pixel, x + pixel,
				y + pixel));
		}

		if (life < 0.42) {
			const float flash = std::max(1.0f,
				cell * static_cast<float>(explosion.radius
					* (0.42 - life) * 2.4));
			view->SetHighColor(kFireWhite);
			view->FillRect(BRect(centreX - flash, centreY - flash,
				centreX + flash, centreY + flash));
		}
	}
	view->SetDrawingMode(B_OP_COPY);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityScreenSaver::_DrawShells(BView* view)
{
	const float cell = static_cast<float>(fCellSize);
	view->SetPenSize(std::max(1.0f, cell * 0.12f));
	for (const godzillac::Shell& shell : fEngine.Shells()) {
		const float x = fCityLeft + static_cast<float>(shell.x) * cell;
		const float y = fCityTop + static_cast<float>(shell.y) * cell;
		const float trail = cell * (shell.missile ? 0.075f : 0.035f);
		view->SetHighColor(shell.missile ? kFireOrange : kFireYellow);
		view->StrokeLine(BPoint(x - static_cast<float>(shell.vx) * trail,
			y - static_cast<float>(shell.vy) * trail), BPoint(x, y));
		const float dot = std::max(1.0f,
			cell * (shell.missile ? 0.20f : 0.14f));
		view->SetHighColor(shell.missile
			? rgb_color { 198, 205, 208, 255 } : kFireWhite);
		view->FillRect(BRect(x - dot, y - dot, x + dot, y + dot));
		if (shell.missile) {
			const double speed = std::hypot(shell.vx, shell.vy);
			if (speed > 0.0) {
				const float noseX = x + static_cast<float>(shell.vx / speed)
					* dot;
				const float noseY = y + static_cast<float>(shell.vy / speed)
					* dot;
				view->SetHighColor(kFireWhite);
				view->FillEllipse(BRect(noseX - dot * 0.45f,
					noseY - dot * 0.45f, noseX + dot * 0.45f,
					noseY + dot * 0.45f));
			}
		}
	}
	view->SetPenSize(1.0f);
}
//---------------------------------------------------------------------------------------------------------------------------------//
