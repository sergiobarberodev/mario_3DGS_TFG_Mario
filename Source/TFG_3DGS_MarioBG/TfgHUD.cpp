#include "TfgHUD.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "HotspotActor.h"
#include "Misc/App.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "TfgMetricsLibrary.h"
#include "TfgPlayerController.h"

static const FLinearColor PanelColor(0.004f, 0.006f, 0.01f, 0.86f);
static const FLinearColor AccentColor(0.72f, 0.36f, 0.09f); // Piedra dorada
static const FLinearColor TextColor(0.75f, 0.77f, 0.8f);
static const FLinearColor DimTextColor(0.32f, 0.35f, 0.4f);

static FString GetDisplayTitle(const AHotspotActor& Hotspot)
{
	return Hotspot.Title.IsEmpty() ? FString(TEXT("(sin título)")) : Hotspot.Title.ToString();
}

void ATfgHUD::ShowMessage(const FString& Text, bool bIsError)
{
	Message = Text;
	MessageColor = bIsError ? FLinearColor(1.f, 0.3f, 0.25f) : FLinearColor(0.4f, 1.f, 0.4f);
	MessageEndTime = GetWorld()->GetRealTimeSeconds() + 2.0;
}

void ATfgHUD::DrawHUD()
{
	Super::DrawHUD();

	Unit = Canvas->ClipY / 1080.f;

	ATfgPlayerController* const Controller = Cast<ATfgPlayerController>(PlayerOwner);
	if (Controller && !Controller->GetMenuItems().IsEmpty())
	{
		DrawMenu(*Controller);
		return;
	}
	LastMousePosition.Reset();
	MenuOpacity = 0.f;
	DrawOpacity = 1.f;

	DrawMetrics();
	if (Controller)
	{
		DrawHotspotMarkers(*Controller);
		DrawOpenHotspot(*Controller);
		if (Controller->IsTouring())
		{
			DrawKeyHints(TEXT("TOUR AUTOMÁTICO"), { { TEXT("T"), TEXT("Salir, o muévete") } }, 1004.f);
		}
		else if (Controller->IsFreeCamera())
		{
			DrawKeyHints(TEXT("CÁMARA LIBRE"), {
				{ TEXT("WASD"), TEXT("Volar") }, { TEXT("Espacio"), TEXT("Subir") }, { TEXT("C"), TEXT("Bajar") }, { TEXT("Mayús"), TEXT("Rápido") } }, 1004.f);
		}
	}

	DrawKeyHints(FString(), {
		{ TEXT("E"), TEXT("Interactuar") }, { TEXT("1-3"), TEXT("Ir a punto") }, { TEXT("T"), TEXT("Tour") }, { TEXT("V"), TEXT("Cámara") },
		{ TEXT("Tab"), TEXT("Colisiones") }, { TEXT("Q"), TEXT("Calidad") }, { TEXT("F9"), TEXT("Guardar CSV") }, { TEXT("H"), TEXT("Ocultar HUD") },
		{ TEXT("Esc / P"), TEXT("Menú") } }, 1052.f);
	if (GetWorld()->GetRealTimeSeconds() < MessageEndTime)
	{
		DrawMessage();
	}
}

void ATfgHUD::DrawMetrics()
{
	// Cuatro veces por segundo, para que los números se puedan leer.
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (Now >= NextMetricsUpdate)
	{
		NextMetricsUpdate = Now + 0.25;
		Metrics = {
			{ TEXT("FPS"), FString::Printf(TEXT("%.1f"), UTfgMetricsLibrary::GetCurrentFPS()) },
			{ TEXT("Frame"), FString::Printf(TEXT("%.2f ms"), UTfgMetricsLibrary::GetFrameTimeMs()) },
			{ TEXT("VRAM"), FString::Printf(TEXT("%d MB"), UTfgMetricsLibrary::GetUsedVRAM()) },
			{ TEXT("Gaussianas"), FText::AsNumber(UTfgMetricsLibrary::GetGaussianCount(this)).ToString() }
		};
	}

	constexpr float Left = 32.f;
	constexpr float Top = 32.f;
	constexpr float Width = 270.f;
	constexpr float Padding = 20.f;
	constexpr float FirstHeight = 78.f;
	constexpr float RowHeight = 32.f;
	DrawPanel(PanelColor, Left, Top, Width, FirstHeight + RowHeight * (Metrics.Num() - 1) + 14.f);
	DrawPanel(AccentColor, Left, Top, Width, 3.f);

	const FString& Fps = Metrics[0].Value;
	DrawStyledText(Fps, FLinearColor::White, Left + Padding, Top + 42.f, 52.f, TEXT("BoldCondensed"));
	DrawStyledText(Metrics[0].Key, AccentColor, Left + Padding + GetTextWidth(Fps, 52.f, TEXT("BoldCondensed")) + 10.f, Top + 52.f, 18.f, TEXT("Bold"), 100);
	for (int32 Index = 1; Index < Metrics.Num(); ++Index)
	{
		const float Y = Top + FirstHeight + RowHeight * (Index - 0.5f);
		const FString& Value = Metrics[Index].Value;
		DrawStyledText(Metrics[Index].Key, TextColor, Left + Padding, Y, 20.f, TEXT("Regular"));
		DrawStyledText(Value, FLinearColor::White, Left + Width - Padding - GetTextWidth(Value, 20.f, TEXT("Medium")), Y, 20.f, TEXT("Medium"));
	}
}

void ATfgHUD::DrawHotspotMarkers(const ATfgPlayerController& Controller)
{
	constexpr float PlateHeight = 40.f;
	constexpr float TextSize = 21.f;
	const AHotspotActor* const Target = Controller.FindHotspotInView();
	const float ScreenWidth = Canvas->ClipX / Unit;

	// Punto de mira
	DrawPanel(Target ? Target->GetTypeColor() : FLinearColor::White, ScreenWidth / 2.f - 3.f, 537.f, 6.f, 6.f);

	for (TActorIterator<AHotspotActor> It(GetWorld()); It; ++It)
	{
		const FVector Screen = Project(It->GetActorLocation());
		if (It->IsHidden() || Screen.Z <= 0.f)
		{
			continue; // Oculto o detrás de la cámara
		}
		const float X = Screen.X / Unit;
		const float Y = Screen.Y / Unit;
		if (X < 0.f || X > ScreenWidth)
		{
			continue;
		}

		const bool bIsTarget = *It == Target;
		const FString Title = GetDisplayTitle(**It);
		const FName Typeface = bIsTarget ? TEXT("Bold") : TEXT("Medium");
		const float KeySpace = bIsTarget ? GetKeyWidth(TEXT("E"), 18.f) + 10.f : 0.f;
		const float Width = 6.f + 14.f + KeySpace + GetTextWidth(Title, TextSize, Typeface) + 16.f;
		// El rótulo empieza en el hotspot y, si no cabe, se mete hacia dentro.
		const float Left = FMath::Max(0.f, FMath::Min(X - 3.f, ScreenWidth - Width));

		DrawPanel(bIsTarget ? PanelColor : PanelColor.CopyWithNewOpacity(0.65f), Left, Y - PlateHeight / 2.f, Width, PlateHeight);
		DrawPanel(It->GetTypeColor(), Left, Y - PlateHeight / 2.f, 6.f, PlateHeight);
		if (bIsTarget)
		{
			DrawKey(TEXT("E"), Left + 20.f, Y, 18.f);
		}
		DrawStyledText(Title, bIsTarget ? FLinearColor::White : TextColor, Left + 20.f + KeySpace, Y, TextSize, Typeface);
	}
}

void ATfgHUD::DrawOpenHotspot(const ATfgPlayerController& Controller)
{
	const AHotspotActor* const Hotspot = Controller.GetOpenHotspot();
	if (!Hotspot)
	{
		return;
	}

	constexpr float Width = 1000.f;
	constexpr float Padding = 32.f;
	constexpr float BarWidth = 6.f;
	constexpr float DescriptionTop = 92.f;
	constexpr float DescriptionSize = 24.f;
	constexpr float LineHeight = 36.f;

	// La imagen va a la derecha, sin deformarse, en un hueco de 300 x 220.
	FVector2f ImageSize = FVector2f::ZeroVector;
	if (UTexture2D* const Image = Hotspot->Image)
	{
		ImageSize = FVector2f(Image->GetSizeX(), Image->GetSizeY());
		ImageSize *= FMath::Min(300.f / ImageSize.X, 220.f / ImageSize.Y);
		Image->SetForceMipLevelsToBeResident(1.f); // El streaming de texturas no tiene en cuenta el HUD
	}
	const float TextWidth = Width - BarWidth - 2.f * Padding - (Hotspot->Image ? ImageSize.X + Padding : 0.f);
	const TArray<FString> Lines = WrapText(Hotspot->Description.ToString(), TextWidth, DescriptionSize, TEXT("Regular"));

	const FLinearColor Color = Hotspot->GetTypeColor();
	const float Height = 2.f * Padding + FMath::Max(DescriptionTop + LineHeight * Lines.Num(), ImageSize.Y);
	const float Left = (Canvas->ClipX / Unit - Width) / 2.f;
	const float Top = 964.f - Height;
	DrawPanel(PanelColor.CopyWithNewOpacity(0.92f), Left, Top, Width, Height);
	DrawPanel(Color, Left, Top, BarWidth, Height);

	if (Hotspot->Image)
	{
		DrawTexture(Hotspot->Image, (Left + Width - Padding - ImageSize.X) * Unit, (Top + Padding) * Unit, ImageSize.X * Unit, ImageSize.Y * Unit, 0.f, 0.f, 1.f, 1.f);
	}

	const float TextLeft = Left + BarWidth + Padding;
	const float TextTop = Top + Padding;
	const FString Title = GetDisplayTitle(*Hotspot);
	const float TitleSize = 42.f * FMath::Min(1.f, TextWidth / GetTextWidth(Title, 42.f, TEXT("BoldCondensed"))); // Un título largo se encoge
	DrawStyledText(Hotspot->GetTypeName().ToString().ToUpper(), Color, TextLeft, TextTop + 8.f, 17.f, TEXT("Bold"), 180);
	DrawStyledText(Title, FLinearColor::White, TextLeft, TextTop + 50.f, TitleSize, TEXT("BoldCondensed"));
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		DrawStyledText(Lines[Index], TextColor, TextLeft, TextTop + DescriptionTop + LineHeight * (Index + 0.5f), DescriptionSize, TEXT("Regular"));
	}
}

void ATfgHUD::DrawMessage()
{
	constexpr float Size = 25.f;
	const float Width = GetTextWidth(Message, Size, TEXT("Medium")) + 56.f;
	const float Left = (Canvas->ClipX / Unit - Width) / 2.f;
	DrawPanel(PanelColor, Left, 110.f, Width, 58.f);
	DrawPanel(MessageColor, Left, 110.f, 6.f, 58.f);
	DrawStyledText(Message, FLinearColor::White, Left + 30.f, 139.f, Size, TEXT("Medium"));
}

void ATfgHUD::DrawKeyHints(const FString& Title, const TArray<TPair<FString, FString>>& Hints, float Y)
{
	const float ScreenWidth = Canvas->ClipX / Unit;
	float Scale = 1.f;
	const auto GetWidth = [&]
	{
		float Width = Title.IsEmpty() ? 0.f : GetTextWidth(Title, 17.f * Scale, TEXT("Bold"), 150) + 28.f * Scale;
		for (const TPair<FString, FString>& Hint : Hints)
		{
			Width += GetKeyWidth(Hint.Key, 16.f * Scale) + 8.f * Scale + GetTextWidth(Hint.Value, 19.f * Scale, TEXT("Regular"));
		}
		return Width + 28.f * Scale * (Hints.Num() - 1);
	};
	Scale = FMath::Min(1.f, (ScreenWidth - 72.f) / GetWidth()); // En ventanas estrechas se encoge

	const float Width = GetWidth();
	float X = (ScreenWidth - Width) / 2.f;
	DrawPanel(PanelColor.CopyWithNewOpacity(0.72f), X - 20.f, Y - 21.f, Width + 40.f, 42.f);
	if (!Title.IsEmpty())
	{
		DrawStyledText(Title, AccentColor, X, Y, 17.f * Scale, TEXT("Bold"), 150);
		X += GetTextWidth(Title, 17.f * Scale, TEXT("Bold"), 150) + 28.f * Scale;
	}
	for (const TPair<FString, FString>& Hint : Hints)
	{
		X += DrawKey(Hint.Key, X, Y, 16.f * Scale) + 8.f * Scale;
		DrawStyledText(Hint.Value, TextColor, X, Y, 19.f * Scale, TEXT("Regular"));
		X += GetTextWidth(Hint.Value, 19.f * Scale, TEXT("Regular")) + 28.f * Scale;
	}
}

float ATfgHUD::DrawKey(const FString& Key, float X, float Y, float Size)
{
	const float Width = GetKeyWidth(Key, Size);
	const float Height = Size * 1.6f;
	DrawPanel(FLinearColor(1.f, 1.f, 1.f, 0.16f), X, Y - Height / 2.f, Width, Height);
	DrawStyledText(Key, FLinearColor::White, X + Width / 2.f, Y, Size, TEXT("Bold"), 0, true);
	return Width;
}

float ATfgHUD::GetKeyWidth(const FString& Key, float Size) const
{
	return FMath::Max(Size * 1.6f, GetTextWidth(Key, Size, TEXT("Bold")) + Size);
}

void ATfgHUD::DrawPanel(const FLinearColor& Color, float X, float Y, float Width, float Height)
{
	DrawGradient(FBox2D(FVector2D(X, Y) * Unit, FVector2D(X + Width, Y + Height) * Unit), Color, Color);
}

float ATfgHUD::GetTextWidth(const FString& Text, float Size, FName Typeface, int32 Spacing) const
{
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(Typeface, Size * Unit * 0.75f);
	const double Pixels = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font).X;
	return float(Pixels) / Unit + Spacing * Size / 1000.f * Text.Len();
}

TArray<FString> ATfgHUD::WrapText(const FString& Text, float Width, float Size, FName Typeface) const
{
	TArray<FString> Paragraphs;
	Text.ParseIntoArrayLines(Paragraphs, false);

	TArray<FString> Lines;
	for (const FString& Paragraph : Paragraphs)
	{
		TArray<FString> Words;
		Paragraph.ParseIntoArrayWS(Words);
		FString Line;
		for (const FString& Word : Words)
		{
			const FString Longer = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
			if (!Line.IsEmpty() && GetTextWidth(Longer, Size, Typeface) > Width)
			{
				Lines.Add(Line);
				Line = Word;
			}
			else
			{
				Line = Longer;
			}
		}
		Lines.Add(Line);
	}
	return Lines;
}

void ATfgHUD::DrawMenu(ATfgPlayerController& Controller)
{
	constexpr float Left = 96.f;
	constexpr float Width = 600.f;
	constexpr float RowHeight = 50.f;
	constexpr float SectionHeight = 58.f;
	const TArray<FTfgMenuItem>& Items = Controller.GetMenuItems();
	const int32 Selected = Controller.GetSelectedMenuItem();
	const bool bJustOpened = MenuOpacity == 0.f;
	MenuOpacity = FMath::Min(1.f, MenuOpacity + FMath::Max(0.01f, float(FApp::GetDeltaTime()) / 0.18f));
	DrawOpacity = MenuOpacity;

	// La escena queda a la vista a la derecha, para apreciar los cambios de calidad.
	const FLinearColor Shade(0.004f, 0.006f, 0.01f);
	const float PanelRight = (Left + Width + 60.f) * Unit;
	DrawGradient(FBox2D(FVector2D::ZeroVector, FVector2D(PanelRight, Canvas->ClipY)), Shade.CopyWithNewOpacity(0.97f), Shade.CopyWithNewOpacity(0.92f));
	DrawGradient(FBox2D(FVector2D(PanelRight, 0.0), FVector2D(PanelRight + 340.f * Unit, Canvas->ClipY)), Shade.CopyWithNewOpacity(0.92f), Shade.CopyWithNewOpacity(0.f));

	DrawStyledText(TEXT("PITIEGUA EN 3D GAUSSIAN SPLATTING"), AccentColor, Left, 104.f, 18.f, TEXT("Bold"), 180);
	DrawStyledText(TEXT("PAUSA"), FLinearColor::White, Left, 160.f, 76.f, TEXT("BoldCondensed"), 40);

	MenuItemBoxes.Reset();
	QualityBoxes.Reset();
	float Y = 226.f;
	for (const FTfgMenuItem& Item : Items)
	{
		if (!Item.Section.IsEmpty())
		{
			DrawStyledText(Item.Section, DimTextColor, Left, Y + 36.f, 16.f, TEXT("Bold"), 200);
			Y += SectionHeight;
		}
		MenuItemBoxes.Emplace(FVector2D(Left - 24.f, Y) * Unit, FVector2D(Left + Width, Y + RowHeight) * Unit);
		Y += RowHeight;
	}

	FVector2D Mouse;
	if (Controller.GetMousePosition(Mouse.X, Mouse.Y))
	{
		const int32 Hovered = FindMenuItemUnderMouse();
		if (LastMousePosition.IsSet() && LastMousePosition.GetValue() != Mouse && Hovered != INDEX_NONE)
		{
			Controller.SelectMenuItem(Hovered);
		}
		LastMousePosition = Mouse;
	}

	const FBox2D& Target = MenuItemBoxes[Selected];
	HighlightY = bJustOpened ? Target.Min.Y : FMath::FInterpTo(HighlightY, Target.Min.Y, FApp::GetDeltaTime(), 22.f);
	const FBox2D Highlight(FVector2D(Target.Min.X, HighlightY), FVector2D(Target.Max.X, HighlightY + RowHeight * Unit));
	DrawGradient(Highlight, AccentColor.CopyWithNewOpacity(0.28f), AccentColor.CopyWithNewOpacity(0.02f));
	DrawGradient(FBox2D(Highlight.Min, FVector2D(Highlight.Min.X + 4.f * Unit, Highlight.Max.Y)), AccentColor, AccentColor);

	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const FBox2D& Row = MenuItemBoxes[Index];
		DrawStyledText(Items[Index].Label, Index == Selected ? FLinearColor::White : TextColor, Left, Row.GetCenter().Y / Unit, 27.f, Index == Selected ? TEXT("Medium") : TEXT("Regular"));
		if (Items[Index].bIsQuality)
		{
			DrawQualitySelector(Row);
		}
	}

	DrawGradient(FBox2D(FVector2D(Left, 938.f) * Unit, FVector2D(Left + Width, 939.5f) * Unit), DimTextColor, DimTextColor.CopyWithNewOpacity(0.f));
	DrawStyledText(Items[Selected].Hint, TextColor, Left, 968.f, 22.f, TEXT("Regular"));
	DrawStyledText(Items[Selected].bIsQuality ? TEXT("Izquierda / Derecha  Cambiar      Esc / P  Cerrar") : TEXT("Arriba / Abajo  Elegir      Intro  Aceptar      Esc / P  Cerrar"), DimTextColor, Left, 1008.f, 18.f, TEXT("Medium"), 20);
}

void ATfgHUD::DrawQualitySelector(const FBox2D& Row)
{
	constexpr float SegmentWidth = 104.f;
	const TArray<FString> Names = UTfgMetricsLibrary::GetQualityPresetNames();
	const FString Current = UTfgMetricsLibrary::GetQualityPreset();
	const double Top = Row.Min.Y + 7.f * Unit;
	const double Bottom = Row.Max.Y - 7.f * Unit;
	const double Left = Row.Max.X - (SegmentWidth * Names.Num() + 12.f) * Unit;

	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		const double X = Left + SegmentWidth * Index * Unit;
		QualityBoxes.Emplace(FVector2D(X, Top), FVector2D(X + (SegmentWidth - 4.f) * Unit, Bottom));
	}
	const int32 Hovered = FindQualityUnderMouse();
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		const bool bActive = Names[Index] == Current;
		const FLinearColor Fill = bActive ? AccentColor : FLinearColor(1.f, 1.f, 1.f, Index == Hovered ? 0.16f : 0.06f);
		DrawGradient(QualityBoxes[Index], Fill, Fill);
		const FVector2D Centre = QualityBoxes[Index].GetCenter() / Unit;
		DrawStyledText(Names[Index], bActive ? FLinearColor(0.01f, 0.01f, 0.015f) : TextColor, Centre.X, Centre.Y, 21.f, bActive ? TEXT("Bold") : TEXT("Medium"), 0, true);
	}
}

void ATfgHUD::DrawStyledText(const FString& Text, const FLinearColor& Color, float X, float Y, float Size, FName Typeface, int32 Spacing, bool bCentred)
{
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(Typeface, Size * Unit * 0.75f); // De píxeles a puntos
	// Se ajusta a píxeles enteros para que no se vea borroso.
	const FVector2D Position(FMath::RoundToDouble(X * Unit), FMath::RoundToDouble(Y * Unit));
	FCanvasTextItem Item(Position, FText::FromString(Text), Font, Color.CopyWithNewOpacity(Color.A * DrawOpacity));
	Item.Font = GEngine->GetMediumFont(); // Sin una fuente del motor no dibuja nada, aunque se vea la de Slate
	Item.HorizSpacingAdjust = Spacing * Size * Unit / 1000.f;
	Item.bCentreX = bCentred;
	Item.bCentreY = true;
	Canvas->DrawItem(Item);
}

void ATfgHUD::DrawGradient(const FBox2D& Box, const FLinearColor& Left, const FLinearColor& Right)
{
	const FVector2D TopRight(Box.Max.X, Box.Min.Y);
	const FVector2D BottomLeft(Box.Min.X, Box.Max.Y);
	const FLinearColor Start = Left.CopyWithNewOpacity(Left.A * DrawOpacity);
	const FLinearColor End = Right.CopyWithNewOpacity(Right.A * DrawOpacity);

	FCanvasUVTri Upper;
	Upper.V0_Pos = Box.Min;
	Upper.V1_Pos = TopRight;
	Upper.V2_Pos = BottomLeft;
	Upper.V0_Color = Upper.V2_Color = Start;
	Upper.V1_Color = End;
	FCanvasUVTri Lower;
	Lower.V0_Pos = TopRight;
	Lower.V1_Pos = Box.Max;
	Lower.V2_Pos = BottomLeft;
	Lower.V0_Color = Lower.V1_Color = End;
	Lower.V2_Color = Start;

	FCanvasTriangleItem Item(TArray<FCanvasUVTri>{ Upper, Lower }, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

int32 ATfgHUD::FindMenuItemUnderMouse() const
{
	return FindBoxUnderMouse(MenuItemBoxes);
}

int32 ATfgHUD::FindQualityUnderMouse() const
{
	return FindBoxUnderMouse(QualityBoxes);
}

int32 ATfgHUD::FindBoxUnderMouse(const TArray<FBox2D>& Boxes) const
{
	FVector2D Mouse;
	return PlayerOwner && PlayerOwner->GetMousePosition(Mouse.X, Mouse.Y)
		? Boxes.IndexOfByPredicate([&Mouse](const FBox2D& Box) { return Box.IsInside(Mouse); })
		: INDEX_NONE;
}
