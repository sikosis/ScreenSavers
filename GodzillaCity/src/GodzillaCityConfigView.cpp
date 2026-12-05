#include "GodzillaCityConfigView.h"

#include <Button.h>
#include <CheckBox.h>
#include <InterfaceDefs.h>
#include <LayoutBuilder.h>
#include <Message.h>
#include <Size.h>
#include <Slider.h>
#include <StringView.h>


namespace {

enum {
	kSpeedChanged = 'gcsd',
	kFireChanged = 'gcfr',
	kDensityChanged = 'gcds',
	kPixelSizeChanged = 'gcpx',
	kNightChanged = 'gcnt',
	kMilitaryChanged = 'gcml',
	kTrafficChanged = 'gctr',
	kRebuildCity = 'gcrb'
};

}


GodzillaCityConfigView::GodzillaCityConfigView(BRect frame, int32_t* speed,
	int32_t* fire, int32_t* density, int32_t* pixelSize, bool* night,
	bool* military, bool* traffic, bool* rebuildRequested)
	:
	BView(frame, "Godzilla City settings", B_FOLLOW_ALL, B_WILL_DRAW),
	fSpeedSlider(new BSlider("speed", "Rampage speed",
		new BMessage(kSpeedChanged), 1, 10, B_HORIZONTAL, B_BLOCK_THUMB)),
	fFireSlider(new BSlider("fire", "Fires and explosions",
		new BMessage(kFireChanged), 0, 10, B_HORIZONTAL, B_BLOCK_THUMB)),
	fDensitySlider(new BSlider("density", "City density",
		new BMessage(kDensityChanged), 1, 10, B_HORIZONTAL, B_BLOCK_THUMB)),
	fPixelSizeSlider(new BSlider("pixel size", "Pixel size",
		new BMessage(kPixelSizeChanged), 4, 24, B_HORIZONTAL, B_BLOCK_THUMB)),
	fNightCheckBox(new BCheckBox("night", "Night city",
		new BMessage(kNightChanged))),
	fMilitaryCheckBox(new BCheckBox("military", "Military response",
		new BMessage(kMilitaryChanged))),
	fTrafficCheckBox(new BCheckBox("traffic", "Traffic",
		new BMessage(kTrafficChanged))),
	fRebuildButton(new BButton("rebuild", "Build a new city",
		new BMessage(kRebuildCity))),
	fSpeed(speed),
	fFire(fire),
	fDensity(density),
	fPixelSize(pixelSize),
	fNight(night),
	fMilitary(military),
	fTraffic(traffic),
	fRebuildRequested(rebuildRequested)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);

	BStringView* title = new BStringView("title", "Godzilla City");
	title->SetFont(be_bold_font);
	title->SetHighUIColor(B_PANEL_TEXT_COLOR);
	BStringView* description = new BStringView("description",
		"A pixel city under siege by a giant monster");
	description->SetFont(be_plain_font);
	description->SetHighUIColor(B_PANEL_TEXT_COLOR);

	fSpeedSlider->SetLimitLabels("Calm", "Terrifying");
	fSpeedSlider->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fSpeedSlider->SetHashMarkCount(10);
	fSpeedSlider->SetExplicitMinSize(BSize(190.0f, 52.0f));
	fSpeedSlider->SetValue(*fSpeed);

	fFireSlider->SetLimitLabels("None", "Inferno");
	fFireSlider->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fFireSlider->SetHashMarkCount(11);
	fFireSlider->SetExplicitMinSize(BSize(190.0f, 52.0f));
	fFireSlider->SetValue(*fFire);

	fDensitySlider->SetLimitLabels("Sparse", "Metropolis");
	fDensitySlider->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fDensitySlider->SetHashMarkCount(10);
	fDensitySlider->SetExplicitMinSize(BSize(190.0f, 52.0f));
	fDensitySlider->SetValue(*fDensity);

	fPixelSizeSlider->SetLimitLabels("Fine", "Chunky");
	fPixelSizeSlider->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fPixelSizeSlider->SetHashMarkCount(11);
	fPixelSizeSlider->SetExplicitMinSize(BSize(190.0f, 52.0f));
	fPixelSizeSlider->SetValue(*fPixelSize);

	fNightCheckBox->SetValue(*fNight ? B_CONTROL_ON : B_CONTROL_OFF);
	fMilitaryCheckBox->SetValue(*fMilitary
		? B_CONTROL_ON : B_CONTROL_OFF);
	fTrafficCheckBox->SetValue(*fTraffic ? B_CONTROL_ON : B_CONTROL_OFF);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(title)
		.Add(description)
		.AddStrut(B_USE_DEFAULT_SPACING)
		.Add(fSpeedSlider)
		.Add(fFireSlider)
		.Add(fDensitySlider)
		.Add(fPixelSizeSlider)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.Add(fNightCheckBox)
			.Add(fTrafficCheckBox)
			.AddGlue()
		.End()
		.Add(fMilitaryCheckBox)
		.AddStrut(B_USE_DEFAULT_SPACING)
		.Add(fRebuildButton)
		.AddGlue();
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityConfigView::AttachedToWindow()
{
	BView::AttachedToWindow();
	fSpeedSlider->SetTarget(this);
	fFireSlider->SetTarget(this);
	fDensitySlider->SetTarget(this);
	fPixelSizeSlider->SetTarget(this);
	fNightCheckBox->SetTarget(this);
	fMilitaryCheckBox->SetTarget(this);
	fTrafficCheckBox->SetTarget(this);
	fRebuildButton->SetTarget(this);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
GodzillaCityConfigView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kSpeedChanged:
			*fSpeed = fSpeedSlider->Value();
			break;
		case kFireChanged:
			*fFire = fFireSlider->Value();
			break;
		case kDensityChanged:
			*fDensity = fDensitySlider->Value();
			*fRebuildRequested = true;
			break;
		case kPixelSizeChanged:
			*fPixelSize = fPixelSizeSlider->Value();
			*fRebuildRequested = true;
			break;
		case kNightChanged:
			*fNight = fNightCheckBox->Value() == B_CONTROL_ON;
			break;
		case kMilitaryChanged:
			*fMilitary = fMilitaryCheckBox->Value() == B_CONTROL_ON;
			break;
		case kTrafficChanged:
			*fTraffic = fTrafficCheckBox->Value() == B_CONTROL_ON;
			break;
		case kRebuildCity:
			*fRebuildRequested = true;
			break;
		default:
			BView::MessageReceived(message);
			break;
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//
