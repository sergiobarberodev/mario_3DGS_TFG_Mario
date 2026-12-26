#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProxyCollisionActor.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;

/**
 * Colisión invisible para los splats, que no tienen malla con la que chocar.
 * Se coloca y se escala sobre suelos y fachadas. En juego está oculta pero bloquea, y
 * UTfgMetricsLibrary::ToggleProxyCollisionVisibility la muestra con DebugColor.
 */
UCLASS(Blueprintable)
class TFG_3DGS_MARIOBG_API AProxyCollisionActor : public AActor
{
	GENERATED_BODY()

public:
	AProxyCollisionActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Tag con el que UTfgMetricsLibrary encuentra los proxies. */
	static const FName ProxyTag;

	/** Color al mostrarla. El canal alfa es la opacidad. Pasa de 1 para que se distinga a pleno sol. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Proxy Collision")
	FLinearColor DebugColor = FLinearColor(0.f, 2.f, 3.f, 0.5f);

	/** Material translúcido con un parámetro de vector "Color". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Proxy Collision", AdvancedDisplay)
	TObjectPtr<UMaterialInterface> DebugMaterial;

protected:
	/** Cubo de 1 m por defecto. Admite cualquier malla que tenga colisión simple. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Proxy Collision")
	TObjectPtr<UStaticMeshComponent> Mesh;
};
