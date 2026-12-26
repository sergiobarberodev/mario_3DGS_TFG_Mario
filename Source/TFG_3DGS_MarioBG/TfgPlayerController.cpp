#include "TfgPlayerController.h"
#include "Components/InputComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "HotspotActor.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "TfgHUD.h"
#include "TfgMetricsLibrary.h"

void ATfgPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ATfgPlayerController::Interact);
	InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ATfgPlayerController::ToggleProxyCollision);
	InputComponent->BindKey(EKeys::F9, IE_Pressed, this, &ATfgPlayerController::SaveBenchmark);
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
	OpenHotspot = Target != Previous ? Target : nullptr;

	if (Previous)
	{
		Previous->StopAudio();
	}
	if (AHotspotActor* const Current = OpenHotspot.Get())
	{
		Current->PlayAudio();
	}
	else if (!Previous)
	{
		ShowMessage(TEXT("No hay ningún hotspot delante"));
	}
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
