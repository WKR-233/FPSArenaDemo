#pragma once

#include "CoreMinimal.h"
#include "ArenaRobotVisual.generated.h"

class UAnimSequence;
class USkeletalMeshComponent;

USTRUCT()
struct FArenaRobotVisual
{
	GENERATED_BODY()

	void Configure(USkeletalMeshComponent* Mesh, float HalfHeight, bool bAlly);
	void Update(USkeletalMeshComponent* Mesh, bool bAlive, bool bMoving, float Now);
	void Attack(float Now);

private:
	UPROPERTY() TObjectPtr<UAnimSequence> Idle;
	UPROPERTY() TObjectPtr<UAnimSequence> Running;
	UPROPERTY() TObjectPtr<UAnimSequence> Strike;
	UPROPERTY() TObjectPtr<UAnimSequence> Death;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> Active;
	float StrikeUntil = -1.f;
};
