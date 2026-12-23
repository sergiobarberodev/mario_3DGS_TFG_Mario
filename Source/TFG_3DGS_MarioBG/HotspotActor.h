#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HotspotActor.generated.h"

class USphereComponent;
class UTexture2D;

/** Punto de interés interactivo: guarda el contenido y delega la apertura del widget en Blueprint. */
UCLASS(Blueprintable)
class TFG_3DGS_MARIOBG_API AHotspotActor : public AActor
{
	GENERATED_BODY()

public:
	AHotspotActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot")
	TObjectPtr<UTexture2D> Image;

	/** Se implementa en el Blueprint hijo para abrir el widget. También se puede llamar desde Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Hotspot")
	void OnInteract();

protected:
	/** Zona de interacción: solo genera eventos de overlap, no bloquea al jugador. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hotspot")
	TObjectPtr<USphereComponent> InteractionSphere;
};
