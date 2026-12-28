#include "RuntimeArenaFloor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInterface.h"

ATraversalCourse::ATraversalCourse()
{
	bReplicates = bAlwaysRelevant = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Steel(TEXT("/Game/Art/Materials/MI_Steel"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Blue(TEXT("/Game/Art/Materials/MI_Ally"));
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Course")));
	auto Block = [this](FName Name, FVector Center, FVector Size, UMaterialInterface* Mat)
	{
		auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Cube.Object);
		Part->SetMaterial(0, Mat);
		Part->SetRelativeLocation(Center);
		Part->SetRelativeScale3D(Size / 100);
		Part->SetCollisionProfileName(TEXT("BlockAll"));
	};
	Block(TEXT("Hurdle"), FVector(0,0,45), FVector(48,300,90), Blue.Object);
	Block(TEXT("Platform"), FVector(480,0,110), FVector(260,540,220), Steel.Object);
	Block(TEXT("Lip"), FVector(480,0,225), FVector(260,540,10), Blue.Object);
}

ARuntimeArenaFloor::ARuntimeArenaFloor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);

	FloorMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FloorMeshComponent"));
	SetRootComponent(FloorMeshComponent);
	FloorMeshComponent->SetRelativeScale3D(FVector(60.0f, 60.0f, 1.0f));
	FloorMeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
	FloorMeshComponent->SetCanEverAffectNavigation(true);
	FloorMeshComponent->SetMobility(EComponentMobility::Static);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> FloorTile(TEXT("/Game/Art/Environments/SM_floor"));
	if (FloorTile.Succeeded())
	{
		FloorMeshComponent->SetStaticMesh(FloorTile.Object);
	}
}
