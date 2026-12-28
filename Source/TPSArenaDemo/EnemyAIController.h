#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemySquadManager.h"
#include "EnemyAIController.generated.h"

class AEnemyCharacter;
class UBehaviorTree;

UCLASS()
class TPSARENADEMO_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIController();

	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arena|AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

private:
	TWeakObjectPtr<class ATPSArenaCharacter> Target;
	float NextDecisionTime = 0.f;
	FEnemyTacticalDecision StabilizeDecision(const FEnemyTacticalDecision& ProposedDecision, AEnemyCharacter* Enemy, AEnemySquadManager* SquadManager);
	void UpdateBlackboard(const FEnemyTacticalDecision& Decision);

	UPROPERTY(EditDefaultsOnly, Category = "Arena|AI")
	float AcceptanceRadius;

	UPROPERTY(EditDefaultsOnly, Category = "Arena|AI")
	float TacticSwitchCooldown;

	EEnemyTacticAction CommittedAction;
	float LastTacticSwitchTime;
	bool bHasCommittedAction;
};
