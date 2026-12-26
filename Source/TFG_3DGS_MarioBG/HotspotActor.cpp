#include "HotspotActor.h"
#include "Components/AudioComponent.h"
#include "Components/SphereComponent.h"

AHotspotActor::AHotspotActor()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->InitSphereRadius(150.f);
	InteractionSphere->SetCollisionProfileName(TEXT("Trigger"));
	SetRootComponent(InteractionSphere);

	AudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("AudioComponent"));
	AudioComponent->SetupAttachment(InteractionSphere);
	AudioComponent->bAutoActivate = false;
}

void AHotspotActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Distingue los tipos en el visor del editor. En juego la esfera no se dibuja.
	InteractionSphere->ShapeColor = GetTypeColor().ToFColor(true);
	InteractionSphere->MarkRenderStateDirty();
}

void AHotspotActor::PlayAudio()
{
	if (Sound)
	{
		AudioComponent->SetSound(Sound);
		AudioComponent->Play();
	}
}

void AHotspotActor::StopAudio()
{
	AudioComponent->Stop();
}

FLinearColor AHotspotActor::GetTypeColor() const
{
	switch (HotspotType)
	{
	case EHotspotType::Historia:
		return FLinearColor(1.f, 0.55f, 0.1f); // Ámbar
	case EHotspotType::Arquitectura:
		return FLinearColor(0.1f, 0.5f, 1.f); // Azul
	case EHotspotType::DetalleTecnico:
		return FLinearColor(0.15f, 0.8f, 0.3f); // Verde
	default:
		return FLinearColor::White;
	}
}
