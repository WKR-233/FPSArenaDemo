#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RuntimeArenaFloor.generated.h"

class UStaticMeshComponent;

UCLASS()
class FPSARENADEMO_API ARuntimeArenaFloor : public AActor
{
	GENERATED_BODY()

public:
	ARuntimeArenaFloor();

private:
	UPROPERTY(VisibleAnywhere, Category = "FPS Arena|Arena")
	TObjectPtr<UStaticMeshComponent> FloorMeshComponent;
};
