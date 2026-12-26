#include "TfgPlayerController.h"
#include "Components/InputComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "HotspotActor.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "TfgFreeCamera.h"
#include "TfgHUD.h"
#include "TfgMetricsLibrary.h"

void ATfgPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ATfgPlayerController::Interact);
	InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ATfgPlayerController::ToggleProxyCollision);
	InputComponent->BindKey(EKeys::F9, IE_Pressed, this, &ATfgPlayerController::SaveBenchmark);
	InputComponent->BindKey(EKeys::V, IE_Pressed, this, &ATfgPlayerController::ToggleFreeCamera);
	InputComponent->BindKey(EKeys::H, IE_Pressed, this, &ATfgPlayerController::ToggleHUD);

	const TPair<FKey, EHotspotType> Shortcuts[] = {
		{ EKeys::One, EHotspotType::Historia },
		{ EKeys::Two, EHotspotType::Arquitectura },
		{ EKeys::Three, EHotspotType::DetalleTecnico }
	};
	for (const TPair<FKey, EHotspotType>& Shortcut : Shortcuts)
	{
		FInputKeyBinding Binding(FInputChord(Shortcut.Key), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ATfgPlayerController::GoToHotspot, Shortcut.Value);
		InputComponent->KeyBindings.Add(MoveTemp(Binding));
	}
}

AHotspotActor* ATfgPlayerController::FindHotspotInView() const
{
	FVector Start;
	FRotator Rotation;
	GetPlayerViewPoint(Start, Rotation);
	const FVector Direction = Rotation.Vector();
	const FVector End = Start + Direction * InteractionDistance;

	// La esfera de los hotspots no bloquea ningún canal, así que se busca por tipo de objeto.
	FCollisionObjectQueryParams ObjectTypes(ECC_WorldDynamic);
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(TfgInteract), false, GetPawn());

	TArray<FHitResult> Hits;
	GetWorld()->LineTraceMultiByObjectType(Hits, Start, End, ObjectTypes, Params);

	// Las esferas son grandes y se solapan: de las que cruza el rayo, vale la que está más centrada en la mira.
	AHotspotActor* Best = nullptr;
	double BestAlignment = -1.0;
	for (const FHitResult& Hit : Hits)
	{
		if (AHotspotActor* Hotspot = Cast<AHotspotActor>(Hit.GetActor()))
		{
			const double Alignment = (Hotspot->GetActorLocation() - Start).GetSafeNormal() | Direction;
			if (Alignment > BestAlignment)
			{
				Best = Hotspot;
				BestAlignment = Alignment;
			}
			continue;
		}
		const UPrimitiveComponent* Component = Hit.GetComponent();
		if (Component && Component->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block)
		{
			break; // Una pared tapa lo que haya detrás
		}
	}
	return Best;
}

void ATfgPlayerController::Interact()
{
	AHotspotActor* const Previous = OpenHotspot.Get();
	AHotspotActor* const Target = FindHotspotInView();

	// Pulsar E otra vez, o sin mirar a ninguno, cierra el que estuviera abierto.
	OpenOnly(Target != Previous ? Target : nullptr);
	if (!Previous && !Target)
	{
		ShowMessage(TEXT("No hay ningún hotspot delante"));
	}
}

void ATfgPlayerController::OpenOnly(AHotspotActor* Hotspot)
{
	if (AHotspotActor* const Previous = OpenHotspot.Get())
	{
		Previous->StopAudio();
	}
	OpenHotspot = Hotspot;
	if (Hotspot)
	{
		Hotspot->PlayAudio();
	}
}

void ATfgPlayerController::ToggleFreeCamera()
{
	if (FreeCamera)
	{
		if (!IsValid(WalkingPawn))
		{
			return;
		}
		WalkingPawn->SetActorHiddenInGame(false);
		Possess(WalkingPawn);
		SetControlRotation(WalkingRotation);
		FreeCamera->Destroy();
		FreeCamera = nullptr;
		WalkingPawn = nullptr;
		ShowMessage(TEXT("Modo: Primera persona"));
		return;
	}

	APawn* const Walker = GetPawn();
	if (!Walker)
	{
		return;
	}
	FVector Location;
	FRotator Rotation;
	GetPlayerViewPoint(Location, Rotation);
	ATfgFreeCamera* const NewCamera = GetWorld()->SpawnActor<ATfgFreeCamera>(Location, FRotator::ZeroRotator);
	if (!NewCamera)
	{
		return;
	}
	NewCamera->SetFieldOfView(PlayerCameraManager->GetFOVAngle());

	WalkingPawn = Walker;
	WalkingRotation = GetControlRotation();
	FreeCamera = NewCamera;
	Walker->SetActorHiddenInGame(true); // Para que el cuerpo no salga en las capturas
	Possess(NewCamera);
	SetControlRotation(WalkingRotation);
	ShowMessage(TEXT("Modo: Cámara libre"));
}

void ATfgPlayerController::ToggleHUD()
{
	if (MyHUD)
	{
		MyHUD->ShowHUD();
	}
}

void ATfgPlayerController::GoToHotspot(EHotspotType Type)
{
	const AHotspotActor* Hotspot = nullptr;
	for (TActorIterator<AHotspotActor> It(GetWorld()); It && !Hotspot; ++It)
	{
		Hotspot = It->HotspotType == Type ? *It : nullptr;
	}
	APawn* const Traveller = GetPawn();
	if (!Hotspot || !Traveller)
	{
		ShowMessage(TEXT("No hay ningún hotspot de esa categoría"), true);
		return;
	}

	FVector Location;
	if (!FindViewLocation(*Hotspot, Location) || !Traveller->TeleportTo(Location, Traveller->GetActorRotation()))
	{
		ShowMessage(TEXT("No hay suelo libre junto al hotspot. Prueba con la cámara libre [V]"), true);
		return;
	}
	if (const ACharacter* const Walker = Cast<ACharacter>(Traveller))
	{
		Walker->GetCharacterMovement()->StopMovementImmediately();
	}
	SetControlRotation((Hotspot->GetActorLocation() - Traveller->GetPawnViewLocation()).Rotation());
	PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.4f, FLinearColor::Black); // Suaviza el salto

	if (OpenHotspot != Hotspot)
	{
		OpenOnly(nullptr);
	}
	ShowMessage(Hotspot->GetTypeName().ToString() + TEXT(": ") + Hotspot->Title.ToString());
}

bool ATfgPlayerController::FindViewLocation(const AHotspotActor& Hotspot, FVector& OutLocation) const
{
	const FVector Target = Hotspot.GetActorLocation();
	const ACharacter* const Walker = Cast<ACharacter>(GetPawn());
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(TfgViewLocation), false, GetPawn());
	bool bFound = false;

	// Primero, el lado desde el que se mira en el sentido de la flecha del hotspot. Si no sirve, se rodea.
	for (const float Angle : { 0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f, 180.f })
	{
		const FVector Side = FRotator(0.f, Hotspot.GetActorRotation().Yaw + Angle, 0.f).Vector();
		FVector Candidate = Target - Side * ViewDistance;
		FVector Eyes = Candidate;
		if (Walker)
		{
			// A pie hace falta suelo: se deja caer la cápsula del personaje hasta 5 m por debajo del hotspot.
			const UCapsuleComponent* const Capsule = Walker->GetCapsuleComponent();
			const FVector Top = Candidate + FVector(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight());
			FHitResult Floor;
			if (!GetWorld()->SweepSingleByChannel(Floor, Top, Top - FVector(0.f, 0.f, 500.f), FQuat::Identity, ECC_Pawn, Capsule->GetCollisionShape(), Params)
				|| Floor.bStartPenetrating || !Walker->GetCharacterMovement()->IsWalkable(Floor))
			{
				continue;
			}
			Candidate = Floor.Location + FVector(0.f, 0.f, 2.f);
			Eyes = Candidate + FVector(0.f, 0.f, Walker->BaseEyeHeight);
		}

		const bool bVisible = !GetWorld()->LineTraceTestByChannel(Eyes, Target, ECC_Visibility, Params);
		if (bVisible || !bFound)
		{
			OutLocation = Candidate;
			bFound = true;
		}
		if (bVisible)
		{
			break;
		}
	}
	return bFound;
}

void ATfgPlayerController::ToggleProxyCollision()
{
	const bool bVisible = UTfgMetricsLibrary::ToggleProxyCollisionVisibility(this);
	ShowMessage(bVisible ? TEXT("Colisiones ProxyCollision: visibles") : TEXT("Colisiones ProxyCollision: ocultas"));
}

void ATfgPlayerController::SaveBenchmark()
{
	FString FilePath;
	if (UTfgMetricsLibrary::ExportBenchmarkSnapshotToCSV(this, FilePath))
	{
		ShowMessage(TEXT("Benchmark guardado en ") + FPaths::GetCleanFilename(FilePath));
	}
	else
	{
		ShowMessage(TEXT("No se ha guardado. ¿Está abierto el CSV en Excel?"), true);
	}
}

void ATfgPlayerController::ShowMessage(const FString& Message, bool bIsError) const
{
	if (ATfgHUD* Hud = GetHUD<ATfgHUD>())
	{
		Hud->ShowMessage(Message, bIsError);
	}
}
