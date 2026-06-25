#include "EnemyAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "EnemyCharacter.h"
#include "FPSArenaCharacter.h"
#include "Kismet/GameplayStatics.h"

AEnemyAIController::AEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	AcceptanceRadius = 85.0f;
	TacticSwitchCooldown = 1.25f;
	CommittedAction = EEnemyTacticAction::Chase;
	LastTacticSwitchTime = -100.0f;
	bHasCommittedAction = false;
}

void AEnemyAIController::BeginPlay()
{
	Super::BeginPlay();

	if (BehaviorTreeAsset)
	{
		RunBehaviorTree(BehaviorTreeAsset);
	}
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (BehaviorTreeAsset)
	{
		RunBehaviorTree(BehaviorTreeAsset);
	}
}

void AEnemyAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority())
	{
		return;
	}

	AEnemyCharacter* Enemy = GetControlledEnemy();
	AEnemySquadManager* SquadManager = FindSquadManager();
	if (!Enemy || !SquadManager)
	{
		return;
	}

	const FEnemyTacticalDecision ProposedDecision = SquadManager->ChooseDecision(Enemy);
	const FEnemyTacticalDecision Decision = StabilizeDecision(ProposedDecision, Enemy, SquadManager);
	Enemy->SetCurrentTactic(Decision.Action);
	UpdateBlackboard(Decision);

	if (Decision.TargetActor)
	{
		const float DistanceToTarget = FVector::Dist(Enemy->GetActorLocation(), Decision.TargetActor->GetActorLocation());
		if (!Enemy->TryAttack(Decision.TargetActor))
		{
			if (DistanceToTarget <= Enemy->GetAttackRange() * 0.95f)
			{
				StopMovement();
				return;
			}

			const bool bDirectChase = Decision.Action == EEnemyTacticAction::Chase || Decision.Action == EEnemyTacticAction::FocusWeakTarget;
			if (bDirectChase && DistanceToTarget > AcceptanceRadius)
			{
				MoveToActor(Decision.TargetActor, AcceptanceRadius, true, true, true);
			}
			else
			{
				MoveToLocation(Decision.MoveLocation, AcceptanceRadius, true, true, true);
			}
		}
	}
}

FEnemyTacticalDecision AEnemyAIController::StabilizeDecision(const FEnemyTacticalDecision& ProposedDecision, AEnemyCharacter* Enemy, AEnemySquadManager* SquadManager)
{
	FEnemyTacticalDecision StableDecision = ProposedDecision;
	if (!Enemy || !SquadManager || !ProposedDecision.TargetActor)
	{
		return StableDecision;
	}

	const float DistanceToTarget = FVector::Dist(Enemy->GetActorLocation(), ProposedDecision.TargetActor->GetActorLocation());
	const bool bInAttackBand = DistanceToTarget <= Enemy->GetAttackRange() * 1.35f;
	if (bInAttackBand)
	{
		StableDecision.Action = EEnemyTacticAction::Chase;
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (!bHasCommittedAction)
	{
		CommittedAction = StableDecision.Action;
		LastTacticSwitchTime = Now;
		bHasCommittedAction = true;
	}
	else if (StableDecision.Action != CommittedAction)
	{
		const bool bUrgentSwitch = StableDecision.Action == EEnemyTacticAction::Retreat || bInAttackBand;
		if (bUrgentSwitch || Now - LastTacticSwitchTime >= TacticSwitchCooldown)
		{
			CommittedAction = StableDecision.Action;
			LastTacticSwitchTime = Now;
		}
		else
		{
			StableDecision.Action = CommittedAction;
		}
	}

	if (AFPSArenaCharacter* TargetCharacter = Cast<AFPSArenaCharacter>(StableDecision.TargetActor))
	{
		StableDecision.MoveLocation = SquadManager->GetMoveLocationForAction(Enemy, TargetCharacter, StableDecision.Action);
	}

	return StableDecision;
}

AEnemyCharacter* AEnemyAIController::GetControlledEnemy() const
{
	return Cast<AEnemyCharacter>(GetPawn());
}

AEnemySquadManager* AEnemyAIController::FindSquadManager() const
{
	TArray<AActor*> Managers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemySquadManager::StaticClass(), Managers);
	return Managers.Num() > 0 ? Cast<AEnemySquadManager>(Managers[0]) : nullptr;
}

void AEnemyAIController::UpdateBlackboard(const FEnemyTacticalDecision& Decision)
{
	if (UBlackboardComponent* BlackboardComponent = GetBlackboardComponent())
	{
		BlackboardComponent->SetValueAsObject(TEXT("TargetActor"), Decision.TargetActor);
		BlackboardComponent->SetValueAsVector(TEXT("MoveLocation"), Decision.MoveLocation);
		BlackboardComponent->SetValueAsEnum(TEXT("TacticAction"), static_cast<uint8>(Decision.Action));
		BlackboardComponent->SetValueAsFloat(TEXT("DecisionScore"), Decision.Score);
	}
}
