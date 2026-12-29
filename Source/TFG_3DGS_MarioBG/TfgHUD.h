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
	 * Texto nítido a cualquier tamaño. Y es el centro de la línea.
	 * @param Typeface Variante de Roboto: Light, Regular, Medium, Bold o BoldCondensed.
	 * @param Spacing Separación entre letras, en milésimas de su tamaño.
	 */
	void DrawStyledText(const FString& Text, const FLinearColor& Color, float X, float Y, float Size, FName Typeface, int32 Spacing = 0, bool bCentred = false);
	/** Rectángulo en píxeles con un degradado horizontal. */
	void DrawGradient(const FBox2D& Box, const FLinearColor& Left, const FLinearColor& Right);
	int32 FindBoxUnderMouse(const TArray<FBox2D>& Boxes) const;

	/** Una fila centrada de teclas con lo que hace cada una, sobre una banda oscura. Se encoge si no cabe. */
	void DrawKeyHints(const FString& Title, const TArray<TPair<FString, FString>>& Hints, float Y);
	/** Una tecla dibujada como un recuadro con su nombre. Devuelve su ancho. */
	float DrawKey(const FString& Key, float X, float Y, float Size);
	float GetKeyWidth(const FString& Key, float Size) const;
	/** Rectángulo de un solo color, en las mismas unidades que las demás medidas. */
	void DrawPanel(const FLinearColor& Color, float X, float Y, float Width, float Height);
	/** Ancho de un texto. Las medidas del HUD están pensadas para 1080 px de alto y se multiplican por Unit. */
	float GetTextWidth(const FString& Text, float Size, FName Typeface, int32 Spacing = 0) const;
	/** Reparte un texto en líneas que quepan en Width. */
	TArray<FString> WrapText(const FString& Text, float Width, float Size, FName Typeface) const;

	float Unit = 1.f;

	/** Nombre y valor de cada métrica. La primera se dibuja en grande. */
	TArray<TPair<FString, FString>> Metrics;
	double NextMetricsUpdate = 0.0;

	FString Message;
	FLinearColor MessageColor;
	double MessageEndTime = 0.0;

	/** Dónde se dibujó cada opción del menú, en píxeles. */
	TArray<FBox2D> MenuItemBoxes;
	TArray<FBox2D> QualityBoxes;
	/** De 0 a 1 mientras aparece el menú. */
	float MenuOpacity = 0.f;
	/** Opacidad de lo que se está dibujando: la del menú, o 1 en el resto del HUD. */
	float DrawOpacity = 1.f;
	/** Altura del resalte, en píxeles, que se desliza hasta la opción elegida. */
	float HighlightY = 0.f;
	/** El ratón solo cambia la opción elegida cuando se mueve, para no estorbar a las flechas. */
	TOptional<FVector2D> LastMousePosition;
};
