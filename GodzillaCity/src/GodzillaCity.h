#ifndef GODZILLA_CITY_H
#define GODZILLA_CITY_H

#include "GodzillaCityEngine.h"

#include <ScreenSaver.h>

#include <cstdint>


class BBitmap;
class BView;
struct BRect;


class GodzillaCityScreenSaver : public BScreenSaver {
public:
	GodzillaCityScreenSaver(BMessage* message, image_id image);
	~GodzillaCityScreenSaver() override;

	status_t SaveState(BMessage* into) const override;
	void StartConfig(BView* view) override;
	status_t StartSaver(BView* view, bool preview) override;
	void StopSaver() override;
	void Draw(BView* view, int32 frame) override;

private:
	void _ApplySettings();
	void _ConfigureCity(const BRect& bounds);
	bool _EnsureBuffer(const BRect& bounds);
	void _UpdateEngine();

	void _DrawScene(BView* view, const BRect& bounds);
	void _DrawCity(BView* view);
	void _DrawBuildingShadows(BView* view);
	void _DrawRoadDetails(BView* view);
	void _DrawStreetLights(BView* view);
	void _DrawTreeDetails(BView* view);
	void _DrawFacades(BView* view);
	void _DrawWindows(BView* view);
	void _DrawBuildingDetails(BView* view);
	void _DrawCars(BView* view);
	void _DrawTanks(BView* view);
	void _DrawJets(BView* view);
	void _DrawGodzilla(BView* view);
	void _DrawBreath(BView* view, double screenX, double screenY);
	void _DrawFires(BView* view);
	void _DrawSmoke(BView* view);
	void _DrawExplosions(BView* view);
	void _DrawShells(BView* view);

	godzillac::Engine fEngine;
	godzillac::Settings fSettings;
	BBitmap* fBuffer;
	BView* fBufferView;
	bigtime_t fLastUpdate;
	int32_t fCellSize;
	float fCityLeft;
	float fCityTop;
	uint32_t fNextSeed;
	bool fRebuildCity;
	bool fPreview;
};


#endif
