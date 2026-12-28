#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemySquadManager.generated.h"

class AEnemyCharacter;
class ATPSArenaCharacter;

UENUM(BlueprintType)
enum class EEnemyTacticAction : uint8
{
	Chase UMETA(DisplayName = "Chase"),
	Flank UMETA(DisplayName = "Flank"),
	HoldDistance UMETA(DisplayName = "Hold Distance"),
	FocusWeakTarget UMETA(DisplayName = "Focus Weak Target"),
	Retreat UMETA(DisplayName = "Retreat")
};

USTRUCT(BlueprintType)
struct FEnemyTacticalDecision
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY(BlueprintReadOnly)
	EEnemyTacticAction Action = EEnemyTacticAction::Chase;

	UPROPERTY(BlueprintReadOnly)
	FVector MoveLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	float Score = 0.0f;
};

UCLASS()
class TPSARENADEMO_API AEnemySquadManager : public AActor
{
	GENERATED_BODY()

public:
	AEnemySquadManager();

	UFUNCTION(BlueprintCallable, Category = "Arena|AI")
	FEnemyTacticalDecision ChooseDecision(AEnemyCharacter* Enemy) const;

	UFUNCTION(BlueprintPure, Category = "Arena|AI")
	float ScoreTargetForEnemy(AEnemyCharacter* Enemy, ATPSArenaCharacter* Candidate) const;

	UFUNCTION(BlueprintPure, Category = "Arena|AI")
	int32 CountNearbyEnemies(FVector Location, float Radius) const;

	FVector GetMoveLocationForAction(AEnemyCharacter* Enemy, ATPSArenaCharacter* Target, EEnemyTacticAction Action) const;

private:
	bool ShouldTakeFlankRole(AEnemyCharacter* Enemy, float DistanceToTarget) const;
	FVector ProjectMoveLocationToNavigation(const FVector& DesiredLocation, const FVector& FallbackLocation) const;
	bool HasLineOfSight(AActor* FromActor, AActor* ToActor) const;

	UPROPERTY(EditAnywhere, Category = "Arena|AI")
	float PreferredCombatDistance;

	UPROPERTY(EditAnywhere, Category = "Arena|AI")
	float FlankDistance;

	UPROPERTY(EditAnywhere, Category = "Arena|AI")
	float NearbyEnemyRadius;
};
