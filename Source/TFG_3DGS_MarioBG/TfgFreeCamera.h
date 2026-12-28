#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TfgFreeCamera.generated.h"

class UCameraComponent;

/** Cámara que vuela sin gravedad ni colisiones. ATfgPlayerController la crea y la controla con la tecla V. */
UCLASS()
class TFG_3DGS_MARIOBG_API ATfgFreeCamera : public APawn
{
	GENERATED_BODY()

public:
	ATfgFreeCamera();

	virtual void Tick(float DeltaTime) override;

	void SetFieldOfView(float Degrees);

	/** false mientras el tour automático mueve la cámara. */
	bool bReadsInput = true;

private:
	/** Velocidad en cm/s. Con Mayús se triplica. */
	static constexpr float Speed = 800.f;

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;
};
