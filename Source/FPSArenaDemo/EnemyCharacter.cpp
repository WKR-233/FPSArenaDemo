#include "EnemyCharacter.h"
#include "EnemyAIController.h"
#include "FPSArenaGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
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

	HealthText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthText"));
	HealthText->SetupAttachment(GetRootComponent());
	HealthText->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	HealthText->SetHorizontalAlignment(EHTA_Center);
	HealthText->SetVerticalAlignment(EVRTA_TextCenter);
	HealthText->SetWorldSize(16.0f);
	HealthText->SetTextRenderColor(FColor::Green);
	HealthText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HealthText->SetHiddenInGame(true);
	HealthText->SetVisibility(false);
	HealthText->SetCastShadow(false);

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
	HitFlashDuration = 0.12f;
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	Visual.Update(GetMesh(), IsAlive(), false, GetWorld()->GetTimeSeconds());
	UpdateHealthText();
}

void AEnemyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Visual.Update(GetMesh(), IsAlive(), GetVelocity().SizeSquared2D() > 100.f, GetWorld()->GetTimeSeconds());
	FaceHealthTextToLocalCamera();
	UpdateHitFlash();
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

	return AppliedDamage;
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
	UpdateHealthText();
}

void AEnemyCharacter::OnRep_Health()
{
	StartHitFlash();
	UpdateHealthText();
	BP_OnHealthChanged(Health);
}

void AEnemyCharacter::OnRep_CurrentTactic()
{
	UpdateHealthText();
}

void AEnemyCharacter::UpdateHealthText()
{
	if (!HealthText)
	{
		return;
	}

	const int32 RoundedHealth = FMath::CeilToInt(FMath::Max(Health, 0.0f));
	const int32 RoundedMaxHealth = FMath::CeilToInt(MaxHealth);
	HealthText->SetText(FText::FromString(FString::Printf(TEXT("%s  %d/%d"), *GetTacticLabel(), RoundedHealth, RoundedMaxHealth)));

	const float HealthRatio = GetHealthRatio();
	if (HealthRatio > 0.6f)
	{
		HealthText->SetTextRenderColor(FColor(80, 255, 90));
	}
	else if (HealthRatio > 0.3f)
	{
		HealthText->SetTextRenderColor(FColor(255, 210, 40));
	}
	else
	{
		HealthText->SetTextRenderColor(FColor(255, 70, 50));
	}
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

FText AEnemyCharacter::GetHealthCaption() const
{
	return HealthText->Text;
}

FVector AEnemyCharacter::GetHealthCaptionLocation() const
{
	return HealthText->GetComponentLocation();
}

void AEnemyCharacter::StartHitFlash()
{
	if (GetWorld())
	{
		LastHitFlashTime = GetWorld()->GetTimeSeconds();
		GetMesh()->SetOverlayMaterial(FlashMaterial);
	}
}

void AEnemyCharacter::UpdateHitFlash()
{
	if (!GetWorld())
	{
		return;
	}

	const float HitAge = GetWorld()->GetTimeSeconds() - LastHitFlashTime;
	if (LastHitFlashTime >= 0.f && HitAge >= HitFlashDuration)
	{
		GetMesh()->SetOverlayMaterial(nullptr);
		LastHitFlashTime = -100.0f;
	}
}

void AEnemyCharacter::DisableForMatchEnd()
{
	if (AController* EnemyController = GetController())
	{
		EnemyController->StopMovement();
	}

	GetCharacterMovement()->DisableMovement();
	SetActorTickEnabled(false);
}

void AEnemyCharacter::FaceHealthTextToLocalCamera()
{
	if (!HealthText || !GetWorld())
	{
		return;
	}

	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!PlayerController || !PlayerController->PlayerCameraManager)
	{
		return;
	}

	const FVector TextLocation = HealthText->GetComponentLocation();
	const FVector CameraLocation = PlayerController->PlayerCameraManager->GetCameraLocation();
	const FRotator LookAtRotation = (CameraLocation - TextLocation).Rotation();
	HealthText->SetWorldRotation(LookAtRotation);
}

void AEnemyCharacter::Die(AController* KillerController)
{
	if (!HasAuthority())
	{
		return;
	}

	if (AFPSArenaGameMode* ArenaGameMode = GetWorld()->GetAuthGameMode<AFPSArenaGameMode>())
	{
		ArenaGameMode->HandleEnemyKilled(this, KillerController);
	}

	BP_OnDeath();
	SetActorEnableCollision(false);
	GetCharacterMovement()->DisableMovement();
	SetLifeSpan(2.0f);
}
