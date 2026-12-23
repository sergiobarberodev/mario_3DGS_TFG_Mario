#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TfgMetricsLibrary.generated.h"

/** Métricas de rendimiento y utilidades de depuración del TFG. */
UCLASS()
class TFG_3DGS_MARIOBG_API UTfgMetricsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** FPS medios suavizados (mismo valor que "stat fps"). */
	UFUNCTION(BlueprintCallable, Category = "TFG|Metrics")
	static float GetCurrentFPS();

	/** Tiempo de frame medio suavizado, en milisegundos (mismo valor que "stat fps"). */
	UFUNCTION(BlueprintCallable, Category = "TFG|Metrics")
	static float GetFrameTimeMs();

	/**
	 * VRAM dedicada que usa este proceso, en MB. No incluye la de otros programas.
	 * En el editor cuenta también la del propio editor. Devuelve 0 si no se puede medir.
	 */
	UFUNCTION(BlueprintCallable, Category = "TFG|Metrics")
	static int32 GetUsedVRAM();

	/** Gaussianas de todos los splats de StarLightGS cargados en la escena, se vean o no en ese momento. */
	UFUNCTION(BlueprintCallable, Category = "TFG|Metrics", meta = (WorldContext = "WorldContextObject"))
	static int32 GetGaussianCount(const UObject* WorldContextObject);

	/**
	 * Alterna la visibilidad de los actores con el tag "ProxyCollision" sin tocar su colisión.
	 * Si alguno está visible, los oculta todos; si no, los muestra todos.
	 * @return true si han quedado visibles.
	 */
	UFUNCTION(BlueprintCallable, Category = "TFG|Collision", meta = (WorldContext = "WorldContextObject"))
	static bool ToggleProxyCollisionVisibility(const UObject* WorldContextObject);
};
