#include "EnemyCharacter.h"
#include "Engine/DamageEvents.h"
#include "EnemyAIController.h"
#include "TPSArenaGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AEnemyCharacter::AEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	AIControllerClass = AEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCapsuleComponent()->InitCapsuleSize(48.0f, 96.0f);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	Visual.Configure(GetMesh(), GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), false);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Flash(TEXT("/Game/Art/Materials/MI_HitFlash"));
	FlashMaterial = Flash.Object;

	GetCharacterMovement()->MaxWalkSpeed = 320.0f;

	MaxHealth = 70.0f;
	Health = MaxHealth;
	CurrentTactic = EEnemyTacticAction::Chase;
	AttackDamage = 20.0f;
	AttackRange = 220.0f;
	AttackCooldown = 1.4f;
	ScoreValue = 1;
	LastAttackTime = -AttackCooldown;
	LastHitFlashTime = -100.0f;
	HitFlashDuration = 0.16f;
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	Visual.Update(GetMesh(), IsAlive(), false, GetWorld()->GetTimeSeconds());
}

void AEnemyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Now = GetWorld()->GetTimeSeconds();
	const bool bMoving = GetVelocity().SizeSquared2D() > 100.f;
	Visual.Update(GetMesh(), IsAlive(), bMoving, Now);
	UpdateHitFlash();
	if (FlinchStart < 0.f) return;

	const float Progress = FMath::Clamp((Now - FlinchStart) / .24f, 0.f, 1.f);
	const float Kick = FMath::SmoothStep(0.f, .2f, Progress)
		- 1.12f * FMath::SmoothStep(.2f, .74f, Progress)
		+ .12f * FMath::SmoothStep(.74f, 1.f, Progress);
	const float Angle = IsAlive() ? FMath::DegreesToRadians(16.f) * Kick : 0.f;
	GetMesh()->SetRelativeRotation(FQuat(FlinchAxis, Angle) * GetBaseRotationOffset());
	if (!IsAlive() || Progress >= 1.f) FlinchStart = -1.f;
}

void AEnemyCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AEnemyCharacter, Health);
	DOREPLIFETIME(AEnemyCharacter, CurrentTactic);
}

float AEnemyCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || !IsAlive())
	{
		return 0.0f;
	}

	const float AppliedDamage = FMath::Min(Health, DamageAmount);
	Health -= AppliedDamage;
	OnRep_Health();

	if (Health <= 0.0f)
	{
		Die(EventInstigator);
	}
	else if (AppliedDamage > 0.f && DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		MulticastFlinch(static_cast<const FPointDamageEvent&>(DamageEvent).ShotDirection);
	}

	return AppliedDamage;
}

void AEnemyCharacter::MulticastFlinch_Implementation(FVector_NetQuantizeNormal Direction)
{
	if (GetNetMode() == NM_DedicatedServer || !IsAlive()) return;
	const FVector Local = GetActorQuat().UnrotateVector(Direction).GetSafeNormal2D();
	if (Local.IsNearlyZero()) return;
	// 受击时只让模型倾斜，保持 AI 移动和胶囊体碰撞不变。
	FlinchAxis = FVector::CrossProduct(FVector::UpVector, Local);
	FlinchStart = GetWorld()->GetTimeSeconds();
}

bool AEnemyCharacter::TryAttack(AActor* TargetActor)
{
	if (!HasAuthority() || !IsAlive() || !TargetActor)
	{
		return false;
	}

	const float Distance = FVector::Dist(GetActorLocation(), TargetActor->GetActorLocation());
	const float Now = GetWorld()->GetTimeSeconds();
	if (Distance > AttackRange || Now - LastAttackTime < AttackCooldown)
	{
		return false;
	}

	LastAttackTime = Now;
	UGameplayStatics::ApplyDamage(TargetActor, AttackDamage, GetController(), this, nullptr);
	MulticastStrike();
	BP_OnAttack(TargetActor);
	return true;
}

void AEnemyCharacter::MulticastStrike_Implementation()
{
	Visual.Attack(GetWorld()->GetTimeSeconds());
}

void AEnemyCharacter::SetCurrentTactic(EEnemyTacticAction NewTactic)
{
	if (!HasAuthority() || CurrentTactic == NewTactic)
	{
		return;
	}

	CurrentTactic = NewTactic;
}

void AEnemyCharacter::OnRep_Health()
{
	StartHitFlash();
	BP_OnHealthChanged(Health);
}

FString AEnemyCharacter::GetTacticLabel() const
{
	switch (CurrentTactic)
	{
	case EEnemyTacticAction::Flank:
		return TEXT("FLANK");
	case EEnemyTacticAction::HoldDistance:
		return TEXT("HOLD");
	case EEnemyTacticAction::FocusWeakTarget:
		return TEXT("FOCUS");
	case EEnemyTacticAction::Retreat:
		return TEXT("RETREAT");
	case EEnemyTacticAction::Chase:
	default:
		return TEXT("CHASE");
	}
}

void AEnemyCharacter::StartHitFlash()
{
	if (!GetWorld() || GetNetMode()==NM_DedicatedServer || !FlashMaterial) return;
	if (!HitTint) HitTint = UMaterialInstanceDynamic::Create(FlashMaterial, this);
	LastHitFlashTime = GetWorld()->GetTimeSeconds();
	HitTint->SetVectorParameterValue(TEXT("Radiance"), FLinearColor(7,5,3));
	// 闪光材质不透明，短暂替换原材质可避免重叠闪烁。
	if (SavedMaterials.IsEmpty())
	{
		for (int32 i=0; i<GetMesh()->GetNumMaterials(); ++i)
		{
			SavedMaterials.Add(GetMesh()->GetMaterial(i));
			GetMesh()->SetMaterial(i, HitTint);
		}
	}
}

void AEnemyCharacter::UpdateHitFlash()
{
	if (!GetWorld() || SavedMaterials.IsEmpty())
	{
		return;
	}

	const float HitAge = GetWorld()->GetTimeSeconds() - LastHitFlashTime;
	if (HitAge < HitFlashDuration)
	{
		HitTint->SetVectorParameterValue(TEXT("Radiance"), FMath::Lerp(FLinearColor(7,5,3),
			FLinearColor(4,.035f,.015f), FMath::SmoothStep(.025f,.09f,HitAge)));
	}
	else
	{
		for (int32 i=0; i<SavedMaterials.Num(); ++i) GetMesh()->SetMaterial(i, SavedMaterials[i]);
		SavedMaterials.Reset();
		LastHitFlashTime = -100.0f;
	}
}

void AEnemyCharacter::DisableForMatchEnd()
{
	LastHitFlashTime = -100.f;
	UpdateHitFlash();
	GetMesh()->SetRelativeRotation(GetBaseRotationOffset());
	if (AController* EnemyController = GetController())
	{
		EnemyController->StopMovement();
	}

	GetCharacterMovement()->DisableMovement();
	SetActorTickEnabled(false);
}

void AEnemyCharacter::Die(AController* KillerController)
{
	if (!HasAuthority())
	{
		return;
	}

	if (ATPSArenaGameMode* ArenaGameMode = GetWorld()->GetAuthGameMode<ATPSArenaGameMode>())
	{
		ArenaGameMode->HandleEnemyKilled(this, KillerController);
	}

	BP_OnDeath();
	// 死亡时解除 AI 控制，避免倒地后继续转向玩家。
	DetachFromControllerPendingDestroy();
	SetActorEnableCollision(false);
	GetCharacterMovement()->DisableMovement();
	ForceNetUpdate();
	SetLifeSpan(2.0f);
}
