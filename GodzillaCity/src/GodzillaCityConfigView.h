#ifndef GODZILLA_CITY_CONFIG_VIEW_H
#define GODZILLA_CITY_CONFIG_VIEW_H

#include <View.h>


class BButton;
class BCheckBox;
class BSlider;


class GodzillaCityConfigView : public BView {
public:
	GodzillaCityConfigView(BRect frame, int32_t* speed, int32_t* fire,
		int32_t* density, int32_t* pixelSize, bool* night, bool* military,
		bool* traffic, bool* rebuildRequested);

	void AttachedToWindow() override;
	void MessageReceived(BMessage* message) override;

private:
	BSlider* fSpeedSlider;
	BSlider* fFireSlider;
	BSlider* fDensitySlider;
	BSlider* fPixelSizeSlider;
	BCheckBox* fNightCheckBox;
	BCheckBox* fMilitaryCheckBox;
	BCheckBox* fTrafficCheckBox;
	BButton* fRebuildButton;
	int32_t* fSpeed;
	int32_t* fFire;
	int32_t* fDensity;
	int32_t* fPixelSize;
	bool* fNight;
	bool* fMilitary;
	bool* fTraffic;
	bool* fRebuildRequested;
};


#endif
