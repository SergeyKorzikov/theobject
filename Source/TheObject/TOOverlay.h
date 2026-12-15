// Vector interface of the game: draws the display list of the application core with Slate.
#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "TO4View.h"
#include "Widgets/SLeafWidget.h"

class FTOFonts
{
public:
	static FTOFonts& Get();
	// Integer point size next to the requested pixel size; Scale brings it to the exact size.
	FSlateFontInfo Font(double PixelSize, int32 Weight, double SpacingPixels, float& Scale);
	// Width in canvas pixels.
	double Width(const FString& Text, double PixelSize, int32 Weight);

private:
	FTOFonts();
	TSharedPtr<const FCompositeFont> Light;
	TSharedPtr<const FCompositeFont> Regular;
};

class STOOverlay : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(STOOverlay) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void Present(const to4::DrawList& InList, double InFade, const to4::Color4& InFadeColor);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.f, 1080.f); }

private:
	to4::DrawList List;
	double Fade;
	to4::Color4 FadeColor;
};
