#include "EnemyCharacter.h"
#include "EnemyAIController.h"
#include "FPSArenaGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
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

	DebugBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DebugBodyMesh"));
	DebugBodyMesh->SetupAttachment(GetRootComponent());
	DebugBodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
	DebugBodyMesh->SetRelativeScale3D(FVector(0.62f, 0.42f, 1.25f));
	DebugBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		DebugBodyMesh->SetStaticMesh(CylinderMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(GetRootComponent());
	HeadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 92.0f));
	HeadMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 0.42f));
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LeftArmMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftArmMesh"));
	LeftArmMesh->SetupAttachment(GetRootComponent());
	LeftArmMesh->SetRelativeLocation(FVector(0.0f, -52.0f, 28.0f));
	LeftArmMesh->SetRelativeScale3D(FVector(0.18f, 0.18f, 0.86f));
	LeftArmMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, -10.0f));
	LeftArmMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	RightArmMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightArmMesh"));
	RightArmMesh->SetupAttachment(GetRootComponent());
	RightArmMesh->SetRelativeLocation(FVector(0.0f, 52.0f, 28.0f));
	RightArmMesh->SetRelativeScale3D(FVector(0.18f, 0.18f, 0.86f));
	RightArmMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 10.0f));
	RightArmMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LeftLegMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftLegMesh"));
	LeftLegMesh->SetupAttachment(GetRootComponent());
	LeftLegMesh->SetRelativeLocation(FVector(0.0f, -18.0f, -70.0f));
	LeftLegMesh->SetRelativeScale3D(FVector(0.2f, 0.2f, 0.8f));
	LeftLegMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	RightLegMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightLegMesh"));
	RightLegMesh->SetupAttachment(GetRootComponent());
	RightLegMesh->SetRelativeLocation(FVector(0.0f, 18.0f, -70.0f));
	RightLegMesh->SetRelativeScale3D(FVector(0.2f, 0.2f, 0.8f));
	RightLegMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (SphereMesh.Succeeded())
	{
		HeadMesh->SetStaticMesh(SphereMesh.Object);
	}

	if (CubeMesh.Succeeded())
	{
		LeftArmMesh->SetStaticMesh(CubeMesh.Object);
		RightArmMesh->SetStaticMesh(CubeMesh.Object);
		LeftLegMesh->SetStaticMesh(CubeMesh.Object);
		RightLegMesh->SetStaticMesh(CubeMesh.Object);
	}

	if (BasicMaterial.Succeeded())
	{
		DebugBodyMesh->SetMaterial(0, BasicMaterial.Object);
		HeadMesh->SetMaterial(0, BasicMaterial.Object);
		LeftArmMesh->SetMaterial(0, BasicMaterial.Object);
		RightArmMesh->SetMaterial(0, BasicMaterial.Object);
		LeftLegMesh->SetMaterial(0, BasicMaterial.Object);
		RightLegMesh->SetMaterial(0, BasicMaterial.Object);
	}

	HealthText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthText"));
	HealthText->SetupAttachment(GetRootComponent());
	HealthText->SetRelativeLocation(FVector(0.0f, 0.0f, 135.0f));
	HealthText->SetHorizontalAlignment(EHTA_Center);
	HealthText->SetVerticalAlignment(EVRTA_TextCenter);
	HealthText->SetWorldSize(34.0f);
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
	Health = MaxHealth;
	EnemyMaterial = DebugBodyMesh ? DebugBodyMesh->CreateAndSetMaterialInstanceDynamic(0) : nullptr;
	if (EnemyMaterial)
	{
		HeadMesh->SetMaterial(0, EnemyMaterial);
		LeftArmMesh->SetMaterial(0, EnemyMaterial);
		RightArmMesh->SetMaterial(0, EnemyMaterial);
		LeftLegMesh->SetMaterial(0, EnemyMaterial);
		RightLegMesh->SetMaterial(0, EnemyMaterial);
		ApplyMeshColor(FLinearColor(0.16f, 0.42f, 0.9f, 1.0f));
	}
	UpdateHealthText();
}

void AEnemyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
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
	StartHitFlash();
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
	BP_OnAttack(TargetActor);
	return true;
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
	HealthText->SetText(FText::FromString(FString::Printf(TEXT("%s\n%d/%d"), *GetTacticLabel(), RoundedHealth, RoundedMaxHealth)));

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

void AEnemyCharacter::StartHitFlash()
{
	if (GetWorld())
	{
		LastHitFlashTime = GetWorld()->GetTimeSeconds();
		ApplyMeshColor(FLinearColor(1.0f, 0.05f, 0.03f, 1.0f));
	}
}

void AEnemyCharacter::UpdateHitFlash()
{
	if (!GetWorld())
	{
		return;
	}

	const float HitAge = GetWorld()->GetTimeSeconds() - LastHitFlashTime;
	if (HitAge > HitFlashDuration && HitAge < HitFlashDuration + 0.1f)
	{
		ApplyMeshColor(FLinearColor(0.16f, 0.42f, 0.9f, 1.0f));
		LastHitFlashTime = -100.0f;
	}
}

void AEnemyCharacter::ApplyMeshColor(const FLinearColor& Color)
{
	if (EnemyMaterial)
	{
		EnemyMaterial->SetVectorParameterValue(TEXT("Color"), Color);
		EnemyMaterial->SetVectorParameterValue(TEXT("BaseColor"), Color);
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
