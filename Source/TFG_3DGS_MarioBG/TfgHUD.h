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

	/** Muestra un aviso durante 2 segundos: en verde, o en rojo si es un error. */
	void ShowMessage(const FString& Text, bool bIsError = false);

	/** Opción del menú de pausa que está bajo el ratón, o INDEX_NONE. */
	int32 FindMenuItemUnderMouse() const;

	/** Perfil gráfico del menú que está bajo el ratón, o INDEX_NONE. */
	int32 FindQualityUnderMouse() const;

private:
	void DrawMetrics();
	void DrawHotspotMarkers(const ATfgPlayerController& Controller);
	void DrawOpenHotspot(const ATfgPlayerController& Controller);
	void DrawMessage();
	void DrawMenu(ATfgPlayerController& Controller);
	void DrawQualitySelector(const FBox2D& Row);
	/**
	 * Texto del menú, nítido a cualquier tamaño. Y es el centro de la línea.
	 * @param Typeface Variante de Roboto: Light, Regular, Medium, Bold o BoldCondensed.
	 * @param Spacing Separación entre letras, en milésimas de su tamaño.
	 */
	void DrawMenuText(const FString& Text, const FLinearColor& Color, float X, float Y, float Size, FName Typeface, int32 Spacing = 0, bool bCentred = false);
	/** Rectángulo en píxeles con un degradado horizontal. */
	void DrawGradient(const FBox2D& Box, const FLinearColor& Left, const FLinearColor& Right);
	int32 FindBoxUnderMouse(const TArray<FBox2D>& Boxes) const;

	/** Las medidas del HUD están pensadas para 1080 px de alto y se multiplican por Unit. */
	void DrawLabel(const FString& Text, const FLinearColor& Color, float X, float Y, float Height);
	void DrawCenteredLabel(const FString& Text, const FLinearColor& Color, float Y, float Height);
	/** Ancho de un texto, en las mismas unidades que las demás medidas. */
	float GetLabelWidth(const FString& Text, float Height) const;
	float GetFontScale(float Height) const;

	float Unit = 1.f;

	TArray<FString> MetricLines;
	double NextMetricsUpdate = 0.0;

	FString Message;
	FLinearColor MessageColor;
	double MessageEndTime = 0.0;

	/** Dónde se dibujó cada opción del menú, en píxeles. */
	TArray<FBox2D> MenuItemBoxes;
	TArray<FBox2D> QualityBoxes;
	/** De 0 a 1 mientras aparece el menú. */
	float MenuOpacity = 0.f;
	/** Altura del resalte, en píxeles, que se desliza hasta la opción elegida. */
	float HighlightY = 0.f;
	/** El ratón solo cambia la opción elegida cuando se mueve, para no estorbar a las flechas. */
	TOptional<FVector2D> LastMousePosition;
};
