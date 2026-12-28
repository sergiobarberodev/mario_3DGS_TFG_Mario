#include "TfgFreeCamera.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

ATfgFreeCamera::ATfgFreeCamera()
{
	PrimaryActorTick.bCanEverTick = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->bUsePawnControlRotation = true;
	RootComponent = Camera;
	BaseEyeHeight = 0.f;
}

void ATfgFreeCamera::SetFieldOfView(float Degrees)
{
	Camera->SetFieldOfView(Degrees);
}

void ATfgFreeCamera::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	APlayerController* const Player = GetController<APlayerController>();
	if (!Player || !bReadsInput)
	{
		return;
	}

	// Las teclas se leen directamente: las acciones de Enhanced Input de la plantilla son del personaje.
	float MouseX = 0.f;
	float MouseY = 0.f;
	Player->GetInputMouseDelta(MouseX, MouseY);
	Player->AddYawInput(MouseX);
	Player->AddPitchInput(-MouseY);

	const auto Axis = [Player](const FKey& Positive, const FKey& Negative)
	{
		return double(Player->IsInputKeyDown(Positive)) - double(Player->IsInputKeyDown(Negative));
	};
	const FRotationMatrix View(Player->GetControlRotation());
	const FVector Direction = View.GetUnitAxis(EAxis::X) * Axis(EKeys::W, EKeys::S)
		+ View.GetUnitAxis(EAxis::Y) * Axis(EKeys::D, EKeys::A)
		+ FVector::UpVector * Axis(EKeys::SpaceBar, EKeys::C);
	const float Boost = Player->IsInputKeyDown(EKeys::LeftShift) ? 3.f : 1.f;
	AddActorWorldOffset(Direction.GetClampedToMaxSize(1.0) * Speed * Boost * DeltaTime);
}
