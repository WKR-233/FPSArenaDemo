#include "EnemySquadManager.h"
#include "EnemyCharacter.h"
#include "TPSArenaCharacter.h"
#include "TPSArenaPlayerState.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"

AEnemySquadManager::AEnemySquadManager()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	PreferredCombatDistance = 760.0f;
	FlankDistance = 900.0f;
	NearbyEnemyRadius = 520.0f;
}

FEnemyTacticalDecision AEnemySquadManager::ChooseDecision(AEnemyCharacter* Enemy) const
{
	FEnemyTacticalDecision Decision;
	if (!Enemy || !Enemy->IsAlive())
	{
		return Decision;
	}

	float BestScore = -TNumericLimits<float>::Max();
	ATPSArenaCharacter* BestTarget = nullptr;
	for (TActorIterator<ATPSArenaCharacter> It(GetWorld()); It; ++It)
	{
		ATPSArenaCharacter* Candidate = *It;
		if (!Candidate || !Candidate->IsAlive())
		{
			continue;
		}

		const float CandidateScore = ScoreTargetForEnemy(Enemy, Candidate);
		if (CandidateScore > BestScore)
		{
			BestScore = CandidateScore;
			BestTarget = Candidate;
		}
	}

	if (!BestTarget)
	{
		return Decision;
	}

	const int32 NearbyEnemies = CountNearbyEnemies(BestTarget->GetActorLocation(), NearbyEnemyRadius);
	const float Distance = FVector::Dist(Enemy->GetActorLocation(), BestTarget->GetActorLocation());
	const float AttackRange = Enemy->GetAttackRange();

	EEnemyTacticAction Action = EEnemyTacticAction::Chase;
	if (Distance <= AttackRange * 1.25f)
	{
		Action = EEnemyTacticAction::Chase;
	}
	else if (Enemy->GetHealthRatio() < 0.28f && NearbyEnemies < 2)
	{
		Action = EEnemyTacticAction::Retreat;
	}
	else if (BestTarget->GetHealth() / BestTarget->GetMaxHealth() < 0.35f)
	{
		Action = EEnemyTacticAction::FocusWeakTarget;
	}
	else if (ShouldTakeFlankRole(Enemy, Distance) || NearbyEnemies >= 2)
	{
		Action = EEnemyTacticAction::Flank;
	}
	else if (Distance < FMath::Max(AttackRange * 1.6f, PreferredCombatDistance * 0.45f))
	{
		Action = EEnemyTacticAction::HoldDistance;
	}

	Decision.TargetActor = BestTarget;
	Decision.Action = Action;
	Decision.Score = BestScore;
	Decision.MoveLocation = GetMoveLocationForAction(Enemy, BestTarget, Action);
	return Decision;
}

float AEnemySquadManager::ScoreTargetForEnemy(AEnemyCharacter* Enemy, ATPSArenaCharacter* Candidate) const
{
	if (!Enemy || !Candidate || !Candidate->IsAlive())
	{
		return -TNumericLimits<float>::Max();
	}

	const float Distance = FVector::Dist(Enemy->GetActorLocation(), Candidate->GetActorLocation());
	const float DistanceScore = FMath::Clamp(1.0f - FMath::Abs(Distance - PreferredCombatDistance) / 1600.0f, -0.4f, 1.0f);
	const float WeakTargetScore = 1.0f - Candidate->GetHealth() / Candidate->GetMaxHealth();
	const float VisibilityScore = HasLineOfSight(Enemy, Candidate) ? 0.35f : -0.15f;
	const int32 NearbyEnemies = CountNearbyEnemies(Candidate->GetActorLocation(), NearbyEnemyRadius);
	const float CrowdPenalty = FMath::Max(0, NearbyEnemies - 2) * -0.28f;

	float PlayerThreatScore = 0.0f;
	if (const ATPSArenaPlayerState* CandidateState = Candidate->GetPlayerState<ATPSArenaPlayerState>())
	{
		PlayerThreatScore = CandidateState->GetScore() * 0.04f;
	}

	// 优先攻击距离近、血量低且可见的目标，避免扎堆。
	return DistanceScore + WeakTargetScore * 0.8f + VisibilityScore + PlayerThreatScore + CrowdPenalty;
}

int32 AEnemySquadManager::CountNearbyEnemies(FVector Location, float Radius) const
{
	int32 Count = 0;
	for (TActorIterator<AEnemyCharacter> It(GetWorld()); It; ++It)
		if (It->IsAlive() && FVector::DistSquared(Location, It->GetActorLocation()) <= FMath::Square(Radius))
			++Count;

	return Count;
}

FVector AEnemySquadManager::GetMoveLocationForAction(AEnemyCharacter* Enemy, ATPSArenaCharacter* Target, EEnemyTacticAction Action) const
{
	if (!Enemy || !Target)
	{
		return FVector::ZeroVector;
	}

	const FVector EnemyLocation = Enemy->GetActorLocation();
	const FVector TargetLocation = Target->GetActorLocation();
	const FVector ToEnemy = (EnemyLocation - TargetLocation).GetSafeNormal2D();
	const float FlankSideSign = Enemy->GetUniqueID() % 2 == 0 ? 1.0f : -1.0f;
	const FVector Side = FVector::CrossProduct(FVector::UpVector, ToEnemy).GetSafeNormal() * FlankSideSign;

	switch (Action)
	{
	case EEnemyTacticAction::Flank:
		return ProjectMoveLocationToNavigation(TargetLocation + Side * FlankDistance + ToEnemy * PreferredCombatDistance * 0.35f, TargetLocation);
	case EEnemyTacticAction::HoldDistance:
		return ProjectMoveLocationToNavigation(TargetLocation + ToEnemy * PreferredCombatDistance, TargetLocation);
	case EEnemyTacticAction::Retreat:
		return ProjectMoveLocationToNavigation(EnemyLocation + ToEnemy * PreferredCombatDistance, EnemyLocation);
	case EEnemyTacticAction::FocusWeakTarget:
	case EEnemyTacticAction::Chase:
	default:
		return ProjectMoveLocationToNavigation(TargetLocation, EnemyLocation);
	}
}

bool AEnemySquadManager::ShouldTakeFlankRole(AEnemyCharacter* Enemy, float DistanceToTarget) const
{
	if (!Enemy || DistanceToTarget < PreferredCombatDistance * .75f) return false;

	const int32 FlankRole = Enemy->GetUniqueID() % 3;
	if (FlankRole == 0) return false;

	const int32 RequiredEnemies = FlankRole == 1 ? 2 : 4;
	int32 Alive = 0;
	for (TActorIterator<AEnemyCharacter> It(GetWorld()); It; ++It)
	{
		if (!It->IsAlive()) continue;
		++Alive;
		if (Alive >= RequiredEnemies) return true;
	}
	return false;
}

FVector AEnemySquadManager::ProjectMoveLocationToNavigation(const FVector& DesiredLocation, const FVector& FallbackLocation) const
{
	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSystem)
	{
		return FallbackLocation;
	}

	FNavLocation ProjectedLocation;
	const FVector QueryExtent(700.0f, 700.0f, 450.0f);
	if (NavSystem->ProjectPointToNavigation(DesiredLocation, ProjectedLocation, QueryExtent))
	{
		return ProjectedLocation.Location;
	}

	if (NavSystem->ProjectPointToNavigation(FallbackLocation, ProjectedLocation, QueryExtent))
	{
		return ProjectedLocation.Location;
	}

	return FallbackLocation;
}

bool AEnemySquadManager::HasLineOfSight(AActor* FromActor, AActor* ToActor) const
{
	if (!FromActor || !ToActor)
	{
		return false;
	}

	FHitResult Hit;
	const FVector Start = FromActor->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
	const FVector End = ToActor->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyTacticalSight), true, FromActor);
	Params.AddIgnoredActor(FromActor);

	GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
	return !Hit.bBlockingHit || Hit.GetActor() == ToActor;
}
