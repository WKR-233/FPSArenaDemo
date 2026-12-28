#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RuntimeArenaFloor.generated.h"

class UStaticMeshComponent;

UCLASS()
class ATraversalCourse : public AActor
{
	GENERATED_BODY()
public:
	ATraversalCourse();
};

UCLASS()
class TPSARENADEMO_API ARuntimeArenaFloor : public AActor
{
	GENERATED_BODY()

public:
	ARuntimeArenaFloor();

private:
	UPROPERTY(VisibleAnywhere, Category = "Arena|Arena")
	TObjectPtr<UStaticMeshComponent> FloorMeshComponent;
};
