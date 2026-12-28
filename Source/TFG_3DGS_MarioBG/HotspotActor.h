#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HotspotActor.generated.h"

class UAudioComponent;
class USoundBase;
class USphereComponent;
class UTexture2D;

/** Categoría de un hotspot: sirve para filtrarlos y para dar color a su marcador. */
UENUM(BlueprintType)
enum class EHotspotType : uint8
{
	Historia,
	Arquitectura,
	DetalleTecnico UMETA(DisplayName = "Detalle técnico")
};

/** Punto de interés interactivo: guarda el contenido y delega la apertura del widget en Blueprint. */
UCLASS(Blueprintable)
class TFG_3DGS_MARIOBG_API AHotspotActor : public AActor
{
	GENERATED_BODY()

public:
	AHotspotActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot")
	TObjectPtr<UTexture2D> Image;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot")
	EHotspotType HotspotType = EHotspotType::Historia;

	/** Locución o sonido opcional. Si está vacío, PlayAudio no hace nada. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hotspot")
	TObjectPtr<USoundBase> Sound;

	/** Se implementa en el Blueprint hijo para abrir el widget. También se puede llamar desde Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category = "Hotspot")
	void OnInteract();

	/** Reproduce Sound desde el principio. */
	UFUNCTION(BlueprintCallable, Category = "Hotspot")
	void PlayAudio();

	UFUNCTION(BlueprintCallable, Category = "Hotspot")
	void StopAudio();

	/** Duración de Sound en segundos. Es 0 si no hay sonido o si se repite sin fin. */
	UFUNCTION(BlueprintPure, Category = "Hotspot")
	float GetAudioDuration() const;

	/** Color del marcador según HotspotType. */
	UFUNCTION(BlueprintPure, Category = "Hotspot")
	FLinearColor GetTypeColor() const;

	/** Nombre de HotspotType para mostrarlo en pantalla. */
	UFUNCTION(BlueprintPure, Category = "Hotspot")
	FText GetTypeName() const;

protected:
	/** Zona de interacción: solo genera eventos de overlap, no bloquea al jugador. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hotspot")
	TObjectPtr<USphereComponent> InteractionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hotspot")
	TObjectPtr<UAudioComponent> AudioComponent;
};
