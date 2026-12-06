#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArenaShotEffect.generated.h"

class UStaticMesh;
class UMaterialInterface;

UCLASS(NotBlueprintable, Transient)
class AArenaShotEffect : public AActor
{
	GENERATED_BODY()
public:
	AArenaShotEffect();
	void ShowShot(const FVector& Muzzle, const FVector& End, bool bHit, const FVector& Normal);

private:
	void Streak(const FVector& Start, const FVector& End, float Width);
	UPROPERTY() TObjectPtr<UStaticMesh> PulseMesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> Glow;
};
