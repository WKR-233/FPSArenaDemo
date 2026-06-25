#include "RuntimeArenaFloor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ARuntimeArenaFloor::ARuntimeArenaFloor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);

	FloorMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FloorMeshComponent"));
	SetRootComponent(FloorMeshComponent);
	FloorMeshComponent->SetRelativeScale3D(FVector(60.0f, 60.0f, 0.2f));
	FloorMeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
	FloorMeshComponent->SetCanEverAffectNavigation(true);
	FloorMeshComponent->SetMobility(EComponentMobility::Static);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		FloorMeshComponent->SetStaticMesh(CubeMesh.Object);
	}
}
