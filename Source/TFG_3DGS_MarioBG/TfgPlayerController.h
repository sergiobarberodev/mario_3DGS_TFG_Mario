#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TfgPlayerController.generated.h"

class AHotspotActor;
class ATfgFreeCamera;
enum class EHotspotType : uint8;

/**
 * Teclas de la aplicación: E abre el hotspot que se mira, 1-3 llevan al hotspot de cada categoría, V alterna la
 * cámara libre, Tab las colisiones proxy, F9 guarda una medición y H oculta el HUD.
 * ATfgHUD dibuja el resultado. BP_FirstPersonPlayerController hereda de esta clase.
 */
UCLASS()
class TFG_3DGS_MARIOBG_API ATfgPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Alcance de la tecla E, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hotspot")
	float InteractionDistance = 1000.f;

	/** Distancia al hotspot al ir a él con 1, 2 o 3, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hotspot")
	float ViewDistance = 300.f;

	/** Hotspot en el centro de la pantalla, o nullptr si no hay ninguno al alcance o lo tapa una pared. */
	AHotspotActor* FindHotspotInView() const;

	/** Hotspot cuya información se está mostrando, o nullptr. */
	AHotspotActor* GetOpenHotspot() const { return OpenHotspot.Get(); }

	bool IsFreeCamera() const { return FreeCamera != nullptr; }

protected:
	virtual void SetupInputComponent() override;

private:
	void Interact();
	void OpenOnly(AHotspotActor* Hotspot);
	void ToggleFreeCamera();
	void ToggleHUD();
	void GoToHotspot(EHotspotType Type);
	/** Busca un sitio libre a ViewDistance del hotspot y con él a la vista. */
	bool FindViewLocation(const AHotspotActor& Hotspot, FVector& OutLocation) const;
	void ToggleProxyCollision();
	void SaveBenchmark();
	void ShowMessage(const FString& Message, bool bIsError = false) const;

	TWeakObjectPtr<AHotspotActor> OpenHotspot;

	/** Solo existe mientras se usa la cámara libre. */
	UPROPERTY()
	TObjectPtr<ATfgFreeCamera> FreeCamera;

	/** Personaje que espera, oculto, y hacia dónde miraba. */
	UPROPERTY()
	TObjectPtr<APawn> WalkingPawn;
	FRotator WalkingRotation;
};
