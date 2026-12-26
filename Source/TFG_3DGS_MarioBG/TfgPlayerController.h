#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TfgPlayerController.generated.h"

class AHotspotActor;

/**
 * Teclas de la aplicación: E abre el hotspot que se mira, Tab alterna las colisiones proxy y F9 guarda una medición.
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

	/** Hotspot en el centro de la pantalla, o nullptr si no hay ninguno al alcance o lo tapa una pared. */
	AHotspotActor* FindHotspotInView() const;

	/** Hotspot cuya información se está mostrando, o nullptr. */
	AHotspotActor* GetOpenHotspot() const { return OpenHotspot.Get(); }

protected:
	virtual void SetupInputComponent() override;

private:
	void Interact();
	void ToggleProxyCollision();
	void SaveBenchmark();
	void ShowMessage(const FString& Message, bool bIsError = false) const;

	TWeakObjectPtr<AHotspotActor> OpenHotspot;
};
