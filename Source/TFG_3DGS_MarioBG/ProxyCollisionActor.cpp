#include "ProxyCollisionActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

const FName AProxyCollisionActor::ProxyTag(TEXT("ProxyCollision"));

AProxyCollisionActor::AProxyCollisionActor()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> TranslucentMaterial(
		TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent"));
	DebugMaterial = TranslucentMaterial.Object;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetMobility(EComponentMobility::Static);
	Mesh->SetStaticMesh(CubeMesh.Object);
	Mesh->SetMaterial(0, DebugMaterial);
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	// Solo es una ayuda visual: no debe alterar la iluminación de la escena.
	Mesh->SetCastShadow(false);
	Mesh->bAffectDistanceFieldLighting = false;
	Mesh->bAffectDynamicIndirectLighting = false;
	SetRootComponent(Mesh);

	Tags.Add(ProxyTag);
	SetHidden(true); // Oculto en juego, visible en el editor. No afecta a la colisión.
}

void AProxyCollisionActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0, DebugMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), DebugColor);
	}
}
