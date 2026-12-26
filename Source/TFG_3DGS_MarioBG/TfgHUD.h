#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "TfgHUD.generated.h"

class ATfgPlayerController;

/** HUD mínimo dibujado en C++: métricas, marcadores de los hotspots, su información y la ayuda de teclas. */
UCLASS()
class TFG_3DGS_MARIOBG_API ATfgHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Muestra un aviso durante unos segundos. */
	void ShowMessage(const FString& Text);

private:
	void DrawMetrics();
	void DrawHotspotMarkers(const ATfgPlayerController& Controller);
	void DrawOpenHotspot(const ATfgPlayerController& Controller);

	/** Las medidas del HUD están pensadas para 1080 px de alto y se multiplican por Unit. */
	void DrawLabel(const FString& Text, const FLinearColor& Color, float X, float Y, float Height);
	void DrawCenteredLabel(const FString& Text, const FLinearColor& Color, float Y, float Height);
	float GetFontScale(float Height) const;

	float Unit = 1.f;

	TArray<FString> MetricLines;
	double NextMetricsUpdate = 0.0;

	FString Message;
	double MessageEndTime = 0.0;
};
