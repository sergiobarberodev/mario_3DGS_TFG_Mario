#include "TfgHUD.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HotspotActor.h"
#include "TfgMetricsLibrary.h"
#include "TfgPlayerController.h"

static const FLinearColor PanelColor(0.f, 0.f, 0.f, 0.6f);

static FString GetDisplayTitle(const AHotspotActor& Hotspot)
{
	return Hotspot.Title.IsEmpty() ? FString(TEXT("(sin título)")) : Hotspot.Title.ToString();
}

void ATfgHUD::ShowMessage(const FString& Text)
{
	Message = Text;
	MessageEndTime = GetWorld()->GetRealTimeSeconds() + 2.5;
}

void ATfgHUD::DrawHUD()
{
	Super::DrawHUD();

	Unit = Canvas->ClipY / 1080.f;

	DrawMetrics();
	if (const ATfgPlayerController* Controller = Cast<ATfgPlayerController>(PlayerOwner))
	{
		DrawHotspotMarkers(*Controller);
		DrawOpenHotspot(*Controller);
	}

	DrawCenteredLabel(TEXT("[E] Interactuar | [Tab] Mostrar/ocultar colisiones | [F9] Guardar CSV"), FLinearColor::White, 1035.f, 24.f);
	if (GetWorld()->GetRealTimeSeconds() < MessageEndTime)
	{
		DrawCenteredLabel(Message, FLinearColor(0.4f, 1.f, 0.4f), 120.f, 34.f);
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

	FTextSizingParameters Sizing(0.f, 0.f, (Width - 2.f * Padding) * Unit, 0.f, GEngine->GetMediumFont());
	Sizing.Scaling = FVector2D(GetFontScale(28.f));
	TArray<FWrappedStringElement> Lines;
	Canvas->WrapString(Sizing, 0.f, Hotspot->Description.ToString(), Lines);

	const float Height = 2.f * Padding + 85.f + LineHeight * Lines.Num();
	const float X = (Canvas->ClipX / Unit - Width) / 2.f;
	float Y = 1000.f - Height;

	DrawRect(PanelColor, X * Unit, Y * Unit, Width * Unit, Height * Unit);
	DrawRect(Hotspot->GetTypeColor(), X * Unit, Y * Unit, 6.f * Unit, Height * Unit);

	Y += Padding;
	DrawLabel(GetDisplayTitle(*Hotspot), FLinearColor::White, X + Padding, Y, 40.f);
	DrawLabel(Hotspot->GetTypeName().ToString(), Hotspot->GetTypeColor(), X + Padding, Y + 45.f, 26.f);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		DrawLabel(Lines[Index].Value, FLinearColor::White, X + Padding, Y + 85.f + LineHeight * Index, 28.f);
	}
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
	float Width = 0.f;
	float Unused = 0.f;
	GetTextSize(Text, Width, Unused, nullptr, GetFontScale(Height));
	DrawLabel(Text, Color, (Canvas->ClipX - Width) / (2.f * Unit), Y, Height);
}

float ATfgHUD::GetFontScale(float Height) const
{
	return Height * Unit / GEngine->GetMediumFont()->GetMaxCharHeight();
}
