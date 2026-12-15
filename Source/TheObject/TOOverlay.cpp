#include "TOOverlay.h"

#include "TOConvert.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

// ---------------------------------------------------------------------------------------------------- fonts

FTOFonts& FTOFonts::Get()
{
	static FTOFonts Instance;
	return Instance;
}

FTOFonts::FTOFonts()
{
	const FString Folder = FPaths::ProjectContentDir() / TEXT("TheObject/Fonts/");
	Light = MakeShared<FStandaloneCompositeFont>(NAME_None, Folder + TEXT("Jost-Light.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	Regular = MakeShared<FStandaloneCompositeFont>(NAME_None, Folder + TEXT("Jost-Regular.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
}

FSlateFontInfo FTOFonts::Font(double PixelSize, int32 Weight, double SpacingPixels, float& Scale)
{
	// Slate sizes are points at 96 dpi
	const double Points = FMath::Max(1.0, PixelSize * 0.75);
	const int32 Size = FMath::Max(1, FMath::CeilToInt((float)Points));
	Scale = (float)(Points / Size);
	FSlateFontInfo Info(Weight <= 300 ? Light : Regular, Size);
	Info.LetterSpacing = FMath::RoundToInt((float)(SpacingPixels / FMath::Max(1.0, PixelSize) * 1000.0));
	return Info;
}

double FTOFonts::Width(const FString& Text, double PixelSize, int32 Weight)
{
	if (Text.IsEmpty())
	{
		return 0.0;
	}
	if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		return Text.Len() * PixelSize * 0.52;
	}
	float Scale = 1.f;
	const FSlateFontInfo Info = Font(PixelSize, Weight, 0.0, Scale);
	const FVector2D Size = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Info);
	return Size.X * Scale;
}

// ---------------------------------------------------------------------------------------------------- widget

void STOOverlay::Construct(const FArguments& InArgs)
{
	Fade = 1.0;
	FadeColor = to4::Color4(0.f, 0.f, 0.f, 1.f);
	SetVisibility(EVisibility::HitTestInvisible);
	ForceVolatile(true);
}

void STOOverlay::Present(const to4::DrawList& InList, double InFade, const to4::Color4& InFadeColor)
{
	List = InList;
	Fade = InFade;
	FadeColor = InFadeColor;
}

// The core works with sRGB components, Slate vertices expect linear ones.
static FLinearColor Tint(const to4::Color4& C, float Alpha)
{
	const FLinearColor L = FLinearColor::FromSRGBColor(FColor((uint8)FMath::Clamp(C.r * 255.f + .5f, 0.f, 255.f), (uint8)FMath::Clamp(C.g * 255.f + .5f, 0.f, 255.f), (uint8)FMath::Clamp(C.b * 255.f + .5f, 0.f, 255.f)));
	return FLinearColor(L.R, L.G, L.B, FMath::Clamp(C.a * Alpha, 0.f, 1.f));
}

int32 STOOverlay::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const float K = Size.Y / 1080.f;        // canvas pixels -> local units
	const float Alpha = InWidgetStyle.GetColorAndOpacityTint().A;
	const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	int32 Layer = LayerId;
	int32 Clips = 0;
	TArray<FVector2D> Points;

	auto Fill = [&](float X, float Y, float W, float H, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2D(X, Y) * K, FVector2D(W, H) * K), White, ESlateDrawEffect::None, Color);
	};

	for (size_t i = 0; i < List.cmds.size(); ++i)
	{
		const to4::DrawCmd& C = List.cmds[i];
		const FLinearColor Color = Tint(C.color, Alpha);
		if (C.kind == to4::DrawCmd::Clip)
		{
			const FGeometry Child = AllottedGeometry.MakeChild(FVector2D(C.w, C.h) * K, FSlateLayoutTransform(FVector2D(C.x, C.y) * K));
			OutDrawElements.PushClip(FSlateClippingZone(Child));
			++Clips;
			continue;
		}
		if (C.kind == to4::DrawCmd::Unclip)
		{
			if (Clips > 0)
			{
				OutDrawElements.PopClip();
				--Clips;
			}
			continue;
		}
		if (Color.A <= 0.002f)
		{
			continue;
		}
		switch (C.kind)
		{
		case to4::DrawCmd::Rect:
			++Layer;
			Fill(C.x, C.y, C.w, C.h, Color);
			++Layer;
			break;
		case to4::DrawCmd::Line:
			Points.Reset();
			for (size_t p = 0; p < C.pts.size(); ++p)
			{
				Points.Add(FVector2D((float)C.pts[p].x, (float)C.pts[p].y) * K);
			}
			if (Points.Num() > 1)
			{
				FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, FMath::Max(1.f, C.width * K));
			}
			break;
		case to4::DrawCmd::Disc:
		{
			// a ring as wide as its own radius covers the whole disc and keeps the smooth edge of Slate lines
			const int32 Segments = FMath::Clamp((int32)(C.w * K * 2.f), 10, 40);
			Points.Reset();
			for (int32 s = 0; s <= Segments; ++s)
			{
				const float A = 2.f * PI * s / Segments;
				Points.Add(FVector2D(C.x + FMath::Cos(A) * C.w * .5f, C.y + FMath::Sin(A) * C.w * .5f) * K);
			}
			FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, FMath::Max(1.f, C.w * K));
			break;
		}
		case to4::DrawCmd::Text:
		{
			const FString Text = TOConvert::Text(C.text);
			if (Text.IsEmpty())
			{
				break;
			}
			float Scale = 1.f;
			const FSlateFontInfo Font = FTOFonts::Get().Font(C.size * K, C.weight, C.spacing * K, Scale);
			const FVector2D Extent = Measure->Measure(Text, Font) * Scale;
			const float Top = (Measure->GetMaxCharacterHeight(Font, 1.f) + Measure->GetBaseline(Font, 1.f)) * Scale;
			FVector2D At(C.x * K, C.y * K - Top);
			if (C.align == 1) At.X -= Extent.X * .5f;
			if (C.align == 2) At.X -= Extent.X;
			const FPaintGeometry Place = AllottedGeometry.ToPaintGeometry(Extent / FMath::Max(Scale, 1e-4f), FSlateLayoutTransform(Scale, At));
			FSlateDrawElement::MakeText(OutDrawElements, Layer, Place, Text, Font, ESlateDrawEffect::None, Color);
			break;
		}
		default:
			break;
		}
	}
	while (Clips-- > 0)
	{
		OutDrawElements.PopClip();
	}
	if (Fade > 0.001)
	{
		++Layer;
		FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), White, ESlateDrawEffect::None, Tint(to4::Color4(FadeColor.r, FadeColor.g, FadeColor.b, (float)Fade), 1.f));
	}
	return Layer;
}
