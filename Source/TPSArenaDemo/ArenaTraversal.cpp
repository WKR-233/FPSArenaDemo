#include "ArenaTraversal.h"
#include "TPSArenaCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Controller.h"
#include "Net/UnrealNetwork.h"

void UArenaTraversal::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UArenaTraversal, Edge, COND_SimulatedOnly);
	DOREPLIFETIME_CONDITION(UArenaTraversal, Normal, COND_SimulatedOnly);
}

uint8 UArenaTraversal::FindEdge(FVector& Point, FVector& Outward) const
{
	const FVector Up = FVector::UpVector;
	const FVector Feet = UpdatedComponent->GetComponentLocation() - Up * CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Start = Feet + Up * 46;
	const FVector Forward = CharacterOwner->GetActorForwardVector();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ArenaEdge), false, CharacterOwner);
	FHitResult Wall, Top;
	if (!GetWorld()->LineTraceSingleByChannel(Wall, Start, Start + Forward*115, ECC_WorldStatic, Query)
		|| FVector::DotProduct(Forward, Wall.ImpactNormal) > -.85 || FMath::Abs(Wall.ImpactNormal.Z) > .1) return Release;
	Outward = Wall.ImpactNormal.GetSafeNormal2D();
	const FVector Inside = Wall.ImpactPoint - Outward*10;
	if (!GetWorld()->LineTraceSingleByChannel(Top, Inside + Up*225, Inside, ECC_WorldStatic, Query)
		|| Top.bStartPenetrating || !IsWalkable(Top) || Top.GetActor()!=Wall.GetActor()) return Release;
	Point = Wall.ImpactPoint;
	Point.Z = Top.ImpactPoint.Z;
	const double Height = Point.Z - Feet.Z;
	if (Height > 160) return Hang;

	// 障碍物另一侧能容下胶囊体就翻过去，否则攀到顶面。
	const double Radius = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const FVector Probe = Point - Outward*(124-Radius-4);
	if (!GetWorld()->LineTraceTestByChannel(Probe+Up*12, Probe-Up*18, ECC_WorldStatic, Query))
		return Vault;
	return Height <= 100 ? LowMount : MidMount;
}

double UArenaTraversal::CrossingDistance() const
{
	return CustomMovementMode == Vault ? 124.0 : CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius()+16.0;
}

// 同步的锚点保持不变，回放移动时用校正后的胶囊体位置。
FVector UArenaTraversal::EdgeAt(const FVector& Position) const
{
	if (MovementMode != MOVE_Custom || CustomMovementMode != Hang) return Edge;
	const FVector Side = FVector::CrossProduct(Normal, FVector::UpVector);
	return Edge + Side * FVector::DotProduct(Position-Edge, Side);
}

void UArenaTraversal::BeginMove(FVector Point, FVector Outward, uint8 Mode)
{
	Edge = Point;
	Normal = Outward;
	StopMovementImmediately();
	if (Mode == Release)
	{
		SetMovementMode(MOVE_Falling);
		Velocity = Normal*190 + FVector::UpVector*100;
	}
	else SetMovementMode(MOVE_Custom, Mode);
	if (CharacterOwner->HasAuthority()) CharacterOwner->ForceNetUpdate();
}

void UArenaTraversal::PhysCustom(float Dt, int32 Iterations)
{
	if (Normal.IsNearlyZero())
	{
		SetMovementMode(MOVE_Falling);
		return;
	}

	const auto* Capsule = CharacterOwner->GetCapsuleComponent();
	const FVector Up = FVector::UpVector;
	const double Radius = Capsule->GetScaledCapsuleRadius()+4;
	const FVector Here = UpdatedComponent->GetComponentLocation();
	const FVector Side = FVector::CrossProduct(Normal, Up);
	const FVector Anchor = EdgeAt(Here);
	FVector Target = Anchor + Normal*Radius - Up*58;
	if (CustomMovementMode == Hang)
	{
		if (Here.Equals(Target, 2))
		{
			const float SideInput = FVector::DotProduct(Acceleration, Side) / GetMaxAcceleration();
			const FVector NextAnchor = Anchor + Side * SideInput * 150 * Dt;

			// 手往前挪时，边缘下方要有墙，上方要留空。
			const FVector Probe = NextAnchor + Side * FMath::Sign(SideInput) * 22 - Up * 8;
			const FVector Outside = Probe + Normal * 12;
			const FVector Inside = Probe - Normal * 12;
			FHitResult WallHit;
			FCollisionQueryParams Query(SCENE_QUERY_STAT(ArenaShimmy), false, CharacterOwner);
			if (!FMath::IsNearlyZero(SideInput) &&
				GetWorld()->LineTraceSingleByChannel(WallHit, Outside, Inside, ECC_WorldStatic, Query) &&
				WallHit.ImpactNormal.Equals(Normal, .05) &&
				!GetWorld()->LineTraceTestByChannel(Outside + Up * 14, Inside + Up * 14, ECC_WorldStatic, Query))
			{
				Target += NextAnchor - Anchor;
			}
		}
	}
	else
	{
		// 先升到边缘上方再前移，越过窄障碍后落到另一侧。
		const double Height = Edge.Z + Capsule->GetScaledCapsuleHalfHeight()+6;
		Target = Here.Z < Height-1 ? FVector(Here.X,Here.Y,Height) :
			Edge - Normal*CrossingDistance() + Up*(Height-Edge.Z);
		if (Here.Equals(Target,1))
		{
			FFindFloorResult Floor;
			FindFloor(Here, Floor, false);
			const bool bHasFloor = Floor.IsWalkableFloor() && Floor.FloorDist <= 10;
			Velocity = bHasFloor ? FVector::ZeroVector : -Normal*180;
			SetMovementMode(bHasFloor ? MOVE_Walking : MOVE_Falling);
			return;
		}
	}
	FHitResult Hit;
	float Speed = 580.f;
	if (CustomMovementMode == MidMount) Speed = 395.f;
	if (CustomMovementMode == LowMount) Speed = 490.f;
	const FVector Delta = (Target - Here).GetClampedToMaxSize(Speed * Dt);
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);
	Velocity = FVector::ZeroVector;
	if (Hit.IsValidBlockingHit() || Hit.bStartPenetrating) SetMovementMode(MOVE_Falling);
}

void ATPSArenaCharacter::Parkour()
{
	if (!IsAlive() || !Controller || Controller->IsMoveInputIgnored() || bIsCrouched) return;
	auto* Move = CastChecked<UArenaTraversal>(GetCharacterMovement());
	FVector Point, Normal;
	if (Move->MovementMode == MOVE_Custom || Move->FindEdge(Point, Normal)) ServerParkour(false);
	else Jump();
}

void ATPSArenaCharacter::Duck()
{
	if (!IsAlive() || !Controller || Controller->IsMoveInputIgnored()) return;
	if (GetCharacterMovement()->MovementMode == MOVE_Custom) ServerParkour(true);
	else Crouch();
}

void ATPSArenaCharacter::ServerParkour_Implementation(bool bDrop)
{
	if (!IsAlive() || bIsCrouched) return;
	auto* Move = CastChecked<UArenaTraversal>(GetCharacterMovement());
	FVector Point = Move->EdgeAt(GetActorLocation()), Normal = Move->Normal;
	uint8 Mode = UArenaTraversal::Release;
	if (Move->MovementMode == MOVE_Custom)
	{
		if (Move->CustomMovementMode != UArenaTraversal::Hang) return;
		if (!bDrop) Mode = UArenaTraversal::Climb;
	}
	else
	{
		if (bDrop) return;
		Mode = Move->FindEdge(Point, Normal);
		if (Mode == UArenaTraversal::Release) return;
	}
	Move->BeginMove(Point, Normal, Mode);
	if (!IsLocallyControlled()) ClientTraverse(Point, Normal, Mode);
}

void ATPSArenaCharacter::ClientTraverse_Implementation(FVector Point, FVector Normal, uint8 Mode)
{
	if (IsAlive()) CastChecked<UArenaTraversal>(GetCharacterMovement())->BeginMove(Point, Normal, Mode);
}
