// Services of the operating system for the application core.
#pragma once

#include "CoreMinimal.h"
#include "TO4View.h"

class FTOHost : public to4::Host
{
public:
	FTOHost();
	virtual bool ReadUser(const std::string& Name, std::string& Out) override;
	virtual bool WriteUser(const std::string& Name, const std::string& Data) override;
	virtual void ApplyDisplay(const to4::DisplaySettings& Display) override;
	virtual std::vector<to4::Resolution> Resolutions() override;
	virtual to4::Resolution FirstPicture() override;
	virtual std::string FirstLanguage() override;
	virtual void Quit() override;
	virtual double TextWidth(const std::string& Text, double Size, int Weight) override;

	// Keeps the rendered picture at the chosen resolution; called every frame with the size of the viewport.
	void FitPicture(const to4::DisplaySettings& Display, const FVector2D& Viewport);

	float Share() const { return PictureShare; }

	bool bQuit;
	// Separate folder for automatic runs, so that they never touch the save of the player.
	FString Folder;

private:
	float PictureShare;
};
