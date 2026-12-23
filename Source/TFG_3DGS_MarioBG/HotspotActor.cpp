#include "HotspotActor.h"
#include "Components/SphereComponent.h"

AHotspotActor::AHotspotActor()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->InitSphereRadius(150.f);
	InteractionSphere->SetCollisionProfileName(TEXT("Trigger"));
	SetRootComponent(InteractionSphere);
}
