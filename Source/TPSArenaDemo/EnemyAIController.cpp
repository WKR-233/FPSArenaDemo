#include "EnemyAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "EnemyCharacter.h"
#include "TPSArenaCharacter.h"
#include "TPSArenaGameMode.h"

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

	auto* Enemy = GetPawn<AEnemyCharacter>();
	if (!HasAuthority() || !Enemy || !Enemy->IsAlive()) return;

	const float Now = GetWorld()->GetTimeSeconds();
	auto* Player = Target.Get();
	const bool bLostTarget = Target.IsStale() || (Player && !Player->IsAlive());
	const bool bUpdateTactics = bLostTarget || Now >= NextDecisionTime;
	FEnemyTacticalDecision Decision;
	if (bUpdateTactics)
	{
		auto* Mode = GetWorld()->GetAuthGameMode<ATPSArenaGameMode>();
		auto* Squad = Mode ? Mode->GetSquadManager() : nullptr;
		if (!IsValid(Squad)) return;
		NextDecisionTime = Now + .2f;
		Decision = StabilizeDecision(Squad->ChooseDecision(Enemy), Enemy, Squad);
		Enemy->SetCurrentTactic(Decision.Action);
		UpdateBlackboard(Decision);
		Player = Cast<ATPSArenaCharacter>(Decision.TargetActor);
		Target = Player;
	}

	// 两次战术决策之间仍逐帧检查近战距离和攻击冷却。
	if (!Player || Enemy->TryAttack(Player)) return;
	const float Distance = Enemy->GetDistanceTo(Player);
	if (Distance <= Enemy->GetAttackRange() * .95f)
	{
		StopMovement();
		return;
	}
	if (!bUpdateTactics) return;
	const bool bChaseTarget = Decision.Action == EEnemyTacticAction::Chase ||
		Decision.Action == EEnemyTacticAction::FocusWeakTarget;
	if (bChaseTarget && Distance > AcceptanceRadius)
	{
		MoveToActor(Player, AcceptanceRadius, true, true, true);
	}
	else
	{
		MoveToLocation(Decision.MoveLocation, AcceptanceRadius, true, true, true);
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
	const bool bUrgent = StableDecision.Action == EEnemyTacticAction::Retreat || bInAttackBand;
	const bool bCoolingDown = Now - LastTacticSwitchTime < TacticSwitchCooldown;
	if (bHasCommittedAction && bCoolingDown && !bUrgent)
	{
		StableDecision.Action = CommittedAction;
	}
	else if (!bHasCommittedAction || StableDecision.Action != CommittedAction)
	{
		CommittedAction = StableDecision.Action;
		LastTacticSwitchTime = Now;
		bHasCommittedAction = true;
	}

	if (StableDecision.Action != ProposedDecision.Action)
	{
		StableDecision.MoveLocation = SquadManager->GetMoveLocationForAction(Enemy, Cast<ATPSArenaCharacter>(StableDecision.TargetActor), StableDecision.Action);
	}

	return StableDecision;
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
