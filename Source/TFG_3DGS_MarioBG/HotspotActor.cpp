#include "HotspotActor.h"
#include "Components/AudioComponent.h"
#include "Components/SphereComponent.h"
#include "Sound/SoundBase.h"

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

float AHotspotActor::GetAudioDuration() const
{
	return Sound && !Sound->IsLooping() ? Sound->GetDuration() : 0.f;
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

FText AHotspotActor::GetTypeName() const
{
	// Escrito aquí porque el DisplayName del enum solo existe en el editor, no en el juego empaquetado.
	switch (HotspotType)
	{
	case EHotspotType::Historia:
		return INVTEXT("Historia");
	case EHotspotType::Arquitectura:
		return INVTEXT("Arquitectura");
	case EHotspotType::DetalleTecnico:
		return INVTEXT("Detalle técnico");
	default:
		return FText::GetEmpty();
	}
}
