#include "TfgHUD.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/SlateFontInfo.h"
#include "HotspotActor.h"
#include "Misc/App.h"
#include "Styling/CoreStyle.h"
#include "TfgMetricsLibrary.h"
#include "TfgPlayerController.h"

static const FLinearColor PanelColor(0.f, 0.f, 0.f, 0.7f);
static const FLinearColor MenuAccent(0.72f, 0.36f, 0.09f); // Piedra dorada
static const FLinearColor MenuText(0.75f, 0.77f, 0.8f);
static const FLinearColor MenuDimText(0.32f, 0.35f, 0.4f);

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

	DrawMetrics();
	if (Controller)
	{
		if (Controller->IsTouring())
		{
			DrawCenteredLabel(TEXT("Tour activo — [T] o moverse para salir"), FLinearColor(1.f, 0.7f, 0.3f), 1008.f, 22.f);
		}
		else if (Controller->IsFreeCamera())
		{
			DrawCenteredLabel(TEXT("Cámara libre: [WASD] Volar | [Espacio] Subir | [C] Bajar | [Mayús] Rápido"), FLinearColor(0.4f, 1.f, 0.4f), 1008.f, 22.f);
		}
		DrawHotspotMarkers(*Controller);
		DrawOpenHotspot(*Controller);
	}

	const FString Help = TEXT("[E] Interactuar | [1-3] Ir a punto | [T] Tour automático | [V] Modo cámara | [Tab] Mostrar/ocultar colisiones | [Q] Calidad | [F9] Guardar CSV | [H] Ocultar HUD | [Esc/P] Menú");
	const float HelpHeight = 24.f * FMath::Min(1.f, (Canvas->ClipX / Unit - 40.f) / GetLabelWidth(Help, 24.f)); // En ventanas estrechas se encoge
	DrawCenteredLabel(Help, FLinearColor::White, 1035.f, HelpHeight);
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
		MetricLines = {
			FString::Printf(TEXT("FPS: %.1f"), UTfgMetricsLibrary::GetCurrentFPS()),
			FString::Printf(TEXT("Frame: %.2f ms"), UTfgMetricsLibrary::GetFrameTimeMs()),
			FString::Printf(TEXT("VRAM: %d MB"), UTfgMetricsLibrary::GetUsedVRAM()),
			FString::Printf(TEXT("Gaussianas: %s"), *FText::AsNumber(UTfgMetricsLibrary::GetGaussianCount(this)).ToString())
		};
	}

	DrawRect(PanelColor, 20.f * Unit, 20.f * Unit, 330.f * Unit, (20.f + 34.f * MetricLines.Num()) * Unit);
	for (int32 Index = 0; Index < MetricLines.Num(); ++Index)
	{
		DrawLabel(MetricLines[Index], FLinearColor::White, 35.f, 30.f + 34.f * Index, 28.f);
	}
}

void ATfgHUD::DrawHotspotMarkers(const ATfgPlayerController& Controller)
{
	const AHotspotActor* const Target = Controller.FindHotspotInView();

	// Punto de mira
	const float Dot = 6.f * Unit;
	DrawRect(Target ? Target->GetTypeColor() : FLinearColor::White, (Canvas->ClipX - Dot) / 2.f, (Canvas->ClipY - Dot) / 2.f, Dot, Dot);

	for (TActorIterator<AHotspotActor> It(GetWorld()); It; ++It)
	{
		const FVector Screen = Project(It->GetActorLocation());
		if (It->IsHidden() || Screen.Z <= 0.f)
		{
			continue; // Oculto o detrás de la cámara
		}

		const bool bIsTarget = *It == Target;
		const float Size = (bIsTarget ? 22.f : 14.f) * Unit;
		DrawRect(It->GetTypeColor(), Screen.X - Size / 2.f, Screen.Y - Size / 2.f, Size, Size);
		DrawLabel((bIsTarget ? TEXT("[E] ") : TEXT("")) + GetDisplayTitle(**It), FLinearColor::White, Screen.X / Unit + 20.f, Screen.Y / Unit - 13.f, 26.f);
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
	constexpr float Padding = 25.f;
	constexpr float LineHeight = 34.f;
	constexpr float DescriptionTop = 85.f;
	constexpr float BarWidth = 12.f;
	constexpr float BorderWidth = 3.f;

	// La imagen va a la derecha, sin deformarse, en un hueco de 300 x 220.
	FVector2f ImageSize = FVector2f::ZeroVector;
	if (UTexture2D* const Image = Hotspot->Image)
	{
		ImageSize = FVector2f(Image->GetSizeX(), Image->GetSizeY());
		ImageSize *= FMath::Min(300.f / ImageSize.X, 220.f / ImageSize.Y);
		Image->SetForceMipLevelsToBeResident(1.f); // El streaming de texturas no tiene en cuenta el HUD
	}
	const float TextWidth = Width - BarWidth - 2.f * Padding - (Hotspot->Image ? ImageSize.X + Padding : 0.f);

	FTextSizingParameters Sizing(0.f, 0.f, TextWidth * Unit, 0.f, GEngine->GetMediumFont());
	Sizing.Scaling = FVector2D(GetFontScale(28.f));
	TArray<FWrappedStringElement> Lines;
	Canvas->WrapString(Sizing, 0.f, Hotspot->Description.ToString(), Lines);

	const FLinearColor Color = Hotspot->GetTypeColor();
	const float Height = 2.f * Padding + FMath::Max(DescriptionTop + LineHeight * Lines.Num(), ImageSize.Y);
	const float Left = (Canvas->ClipX / Unit - Width) / 2.f;
	const float Top = 1000.f - Height;

	// Fondo, borde y barra lateral con el color de la categoría
	DrawRect(PanelColor, Left * Unit, Top * Unit, Width * Unit, Height * Unit);
	DrawRect(Color, Left * Unit, Top * Unit, BarWidth * Unit, Height * Unit);
	DrawRect(Color, Left * Unit, Top * Unit, Width * Unit, BorderWidth * Unit);
	DrawRect(Color, Left * Unit, (Top + Height - BorderWidth) * Unit, Width * Unit, BorderWidth * Unit);
	DrawRect(Color, (Left + Width - BorderWidth) * Unit, Top * Unit, BorderWidth * Unit, Height * Unit);

	if (Hotspot->Image)
	{
		DrawTexture(Hotspot->Image, (Left + Width - Padding - ImageSize.X) * Unit, (Top + Padding) * Unit, ImageSize.X * Unit, ImageSize.Y * Unit, 0.f, 0.f, 1.f, 1.f);
	}

	const float TextLeft = Left + BarWidth + Padding;
	const float TextTop = Top + Padding;
	const FString Title = GetDisplayTitle(*Hotspot);
	const float TitleHeight = 40.f * FMath::Min(1.f, TextWidth / GetLabelWidth(Title, 40.f)); // Un título largo se encoge
	DrawLabel(Title, FLinearColor::White, TextLeft, TextTop, TitleHeight);
	DrawLabel(Hotspot->GetTypeName().ToString(), Color, TextLeft, TextTop + 45.f, 26.f);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		DrawLabel(Lines[Index].Value, FLinearColor::White, TextLeft, TextTop + DescriptionTop + LineHeight * Index, 28.f);
	}
}

void ATfgHUD::DrawMessage()
{
	const float Width = GetLabelWidth(Message, 34.f) + 60.f;
	const float Left = (Canvas->ClipX / Unit - Width) / 2.f;
	DrawRect(PanelColor, Left * Unit, 110.f * Unit, Width * Unit, 60.f * Unit);
	DrawRect(MessageColor, Left * Unit, 166.f * Unit, Width * Unit, 4.f * Unit);
	DrawCenteredLabel(Message, MessageColor, 120.f, 34.f);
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

	// La escena queda a la vista a la derecha, para apreciar los cambios de calidad.
	const FLinearColor Shade(0.004f, 0.006f, 0.01f);
	const float PanelRight = (Left + Width + 60.f) * Unit;
	DrawGradient(FBox2D(FVector2D::ZeroVector, FVector2D(PanelRight, Canvas->ClipY)), Shade.CopyWithNewOpacity(0.97f), Shade.CopyWithNewOpacity(0.92f));
	DrawGradient(FBox2D(FVector2D(PanelRight, 0.0), FVector2D(PanelRight + 340.f * Unit, Canvas->ClipY)), Shade.CopyWithNewOpacity(0.92f), Shade.CopyWithNewOpacity(0.f));

	DrawMenuText(TEXT("PITIEGUA EN 3D GAUSSIAN SPLATTING"), MenuAccent, Left, 104.f, 18.f, TEXT("Bold"), 180);
	DrawMenuText(TEXT("PAUSA"), FLinearColor::White, Left, 160.f, 76.f, TEXT("BoldCondensed"), 40);

	MenuItemBoxes.Reset();
	QualityBoxes.Reset();
	float Y = 226.f;
	for (const FTfgMenuItem& Item : Items)
	{
		if (!Item.Section.IsEmpty())
		{
			DrawMenuText(Item.Section, MenuDimText, Left, Y + 36.f, 16.f, TEXT("Bold"), 200);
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
	DrawGradient(Highlight, MenuAccent.CopyWithNewOpacity(0.28f), MenuAccent.CopyWithNewOpacity(0.02f));
	DrawGradient(FBox2D(Highlight.Min, FVector2D(Highlight.Min.X + 4.f * Unit, Highlight.Max.Y)), MenuAccent, MenuAccent);

	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const FBox2D& Row = MenuItemBoxes[Index];
		DrawMenuText(Items[Index].Label, Index == Selected ? FLinearColor::White : MenuText, Left, Row.GetCenter().Y / Unit, 27.f, Index == Selected ? TEXT("Medium") : TEXT("Regular"));
		if (Items[Index].bIsQuality)
		{
			DrawQualitySelector(Row);
		}
	}

	DrawGradient(FBox2D(FVector2D(Left, 938.f) * Unit, FVector2D(Left + Width, 939.5f) * Unit), MenuDimText, MenuDimText.CopyWithNewOpacity(0.f));
	DrawMenuText(Items[Selected].Hint, MenuText, Left, 968.f, 22.f, TEXT("Regular"));
	DrawMenuText(Items[Selected].bIsQuality ? TEXT("Izquierda / Derecha  Cambiar      Esc / P  Cerrar") : TEXT("Arriba / Abajo  Elegir      Intro  Aceptar      Esc / P  Cerrar"), MenuDimText, Left, 1008.f, 18.f, TEXT("Medium"), 20);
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
		const FLinearColor Fill = bActive ? MenuAccent : FLinearColor(1.f, 1.f, 1.f, Index == Hovered ? 0.16f : 0.06f);
		DrawGradient(QualityBoxes[Index], Fill, Fill);
		const FVector2D Centre = QualityBoxes[Index].GetCenter() / Unit;
		DrawMenuText(Names[Index], bActive ? FLinearColor(0.01f, 0.01f, 0.015f) : MenuText, Centre.X, Centre.Y, 21.f, bActive ? TEXT("Bold") : TEXT("Medium"), 0, true);
	}
}

void ATfgHUD::DrawMenuText(const FString& Text, const FLinearColor& Color, float X, float Y, float Size, FName Typeface, int32 Spacing, bool bCentred)
{
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(Typeface, Size * Unit * 0.75f); // De píxeles a puntos
	FCanvasTextItem Item(FVector2D(X, Y) * Unit, FText::FromString(Text), Font, Color.CopyWithNewOpacity(Color.A * MenuOpacity));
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
	const FLinearColor Start = Left.CopyWithNewOpacity(Left.A * MenuOpacity);
	const FLinearColor End = Right.CopyWithNewOpacity(Right.A * MenuOpacity);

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

void ATfgHUD::DrawLabel(const FString& Text, const FLinearColor& Color, float X, float Y, float Height)
{
	const float Scale = GetFontScale(Height);
	const float Shadow = FMath::Max(1.f, 2.f * Unit);
	DrawText(Text, FLinearColor::Black, X * Unit + Shadow, Y * Unit + Shadow, nullptr, Scale);
	DrawText(Text, Color, X * Unit, Y * Unit, nullptr, Scale);
}

void ATfgHUD::DrawCenteredLabel(const FString& Text, const FLinearColor& Color, float Y, float Height)
{
	DrawLabel(Text, Color, (Canvas->ClipX / Unit - GetLabelWidth(Text, Height)) / 2.f, Y, Height);
}

float ATfgHUD::GetLabelWidth(const FString& Text, float Height) const
{
	float Width = 0.f;
	float Unused = 0.f;
	GetTextSize(Text, Width, Unused, nullptr, GetFontScale(Height));
	return Width / Unit;
}

float ATfgHUD::GetFontScale(float Height) const
{
	return Height * Unit / GEngine->GetMediumFont()->GetMaxCharHeight();
}
