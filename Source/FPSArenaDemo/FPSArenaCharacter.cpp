#include "FPSArenaCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "EnemyCharacter.h"
#include "Engine/StaticMesh.h"
#include "FPSArenaGameMode.h"
#include "FPSArenaHUD.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AFPSArenaCharacter::AFPSArenaCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
	FirstPersonCamera->bUsePawnControlRotation = true;

	ThirdPersonBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThirdPersonBodyMesh"));
	ThirdPersonBodyMesh->SetupAttachment(GetRootComponent());
	ThirdPersonBodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	ThirdPersonBodyMesh->SetRelativeScale3D(FVector(0.46f, 0.34f, 1.08f));
	ThirdPersonBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ThirdPersonBodyMesh->SetOwnerNoSee(true);

	ThirdPersonHeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThirdPersonHeadMesh"));
	ThirdPersonHeadMesh->SetupAttachment(GetRootComponent());
	ThirdPersonHeadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 82.0f));
	ThirdPersonHeadMesh->SetRelativeScale3D(FVector(0.34f, 0.34f, 0.34f));
	ThirdPersonHeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ThirdPersonHeadMesh->SetOwnerNoSee(true);

	ThirdPersonLeftArmMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThirdPersonLeftArmMesh"));
	ThirdPersonLeftArmMesh->SetupAttachment(GetRootComponent());
	ThirdPersonLeftArmMesh->SetRelativeLocation(FVector(2.0f, -37.0f, 19.0f));
	ThirdPersonLeftArmMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, -8.0f));
	ThirdPersonLeftArmMesh->SetRelativeScale3D(FVector(0.14f, 0.14f, 0.72f));
	ThirdPersonLeftArmMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ThirdPersonLeftArmMesh->SetOwnerNoSee(true);

	ThirdPersonRightArmMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThirdPersonRightArmMesh"));
	ThirdPersonRightArmMesh->SetupAttachment(GetRootComponent());
	ThirdPersonRightArmMesh->SetRelativeLocation(FVector(2.0f, 37.0f, 19.0f));
	ThirdPersonRightArmMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 8.0f));
	ThirdPersonRightArmMesh->SetRelativeScale3D(FVector(0.14f, 0.14f, 0.72f));
	ThirdPersonRightArmMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ThirdPersonRightArmMesh->SetOwnerNoSee(true);

	ThirdPersonLeftLegMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThirdPersonLeftLegMesh"));
	ThirdPersonLeftLegMesh->SetupAttachment(GetRootComponent());
	ThirdPersonLeftLegMesh->SetRelativeLocation(FVector(0.0f, -15.0f, -62.0f));
	ThirdPersonLeftLegMesh->SetRelativeScale3D(FVector(0.16f, 0.16f, 0.72f));
	ThirdPersonLeftLegMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ThirdPersonLeftLegMesh->SetOwnerNoSee(true);

	ThirdPersonRightLegMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThirdPersonRightLegMesh"));
	ThirdPersonRightLegMesh->SetupAttachment(GetRootComponent());
	ThirdPersonRightLegMesh->SetRelativeLocation(FVector(0.0f, 15.0f, -62.0f));
	ThirdPersonRightLegMesh->SetRelativeScale3D(FVector(0.16f, 0.16f, 0.72f));
	ThirdPersonRightLegMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ThirdPersonRightLegMesh->SetOwnerNoSee(true);

	ThirdPersonWeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThirdPersonWeaponMesh"));
	ThirdPersonWeaponMesh->SetupAttachment(GetRootComponent());
	ThirdPersonWeaponMesh->SetRelativeLocation(FVector(45.0f, 22.0f, 24.0f));
	ThirdPersonWeaponMesh->SetRelativeScale3D(FVector(0.78f, 0.12f, 0.12f));
	ThirdPersonWeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ThirdPersonWeaponMesh->SetOwnerNoSee(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (CylinderMesh.Succeeded())
	{
		ThirdPersonBodyMesh->SetStaticMesh(CylinderMesh.Object);
	}

	if (SphereMesh.Succeeded())
	{
		ThirdPersonHeadMesh->SetStaticMesh(SphereMesh.Object);
	}

	if (CubeMesh.Succeeded())
	{
		ThirdPersonLeftArmMesh->SetStaticMesh(CubeMesh.Object);
		ThirdPersonRightArmMesh->SetStaticMesh(CubeMesh.Object);
		ThirdPersonLeftLegMesh->SetStaticMesh(CubeMesh.Object);
		ThirdPersonRightLegMesh->SetStaticMesh(CubeMesh.Object);
		ThirdPersonWeaponMesh->SetStaticMesh(CubeMesh.Object);
	}

	if (BasicMaterial.Succeeded())
	{
		ThirdPersonBodyMesh->SetMaterial(0, BasicMaterial.Object);
		ThirdPersonHeadMesh->SetMaterial(0, BasicMaterial.Object);
		ThirdPersonLeftArmMesh->SetMaterial(0, BasicMaterial.Object);
		ThirdPersonRightArmMesh->SetMaterial(0, BasicMaterial.Object);
		ThirdPersonLeftLegMesh->SetMaterial(0, BasicMaterial.Object);
		ThirdPersonRightLegMesh->SetMaterial(0, BasicMaterial.Object);
		ThirdPersonWeaponMesh->SetMaterial(0, BasicMaterial.Object);
	}

	GetCharacterMovement()->MaxWalkSpeed = 650.0f;

	MaxHealth = 100.0f;
	Health = MaxHealth;
	WeaponDamage = 35.0f;
	FireRange = 10000.0f;
	FireCooldown = 0.18f;
	HitSweepRadius = 35.0f;
	LastFireTime = -FireCooldown;
	PlayerModelMaterial = nullptr;
}

void AFPSArenaCharacter::BeginPlay()
{
	Super::BeginPlay();

	PlayerModelMaterial = ThirdPersonBodyMesh ? ThirdPersonBodyMesh->CreateAndSetMaterialInstanceDynamic(0) : nullptr;
	if (PlayerModelMaterial)
	{
		ThirdPersonHeadMesh->SetMaterial(0, PlayerModelMaterial);
		ThirdPersonLeftArmMesh->SetMaterial(0, PlayerModelMaterial);
		ThirdPersonRightArmMesh->SetMaterial(0, PlayerModelMaterial);
		ThirdPersonLeftLegMesh->SetMaterial(0, PlayerModelMaterial);
		ThirdPersonRightLegMesh->SetMaterial(0, PlayerModelMaterial);
		ThirdPersonWeaponMesh->SetMaterial(0, PlayerModelMaterial);
		ApplyPlayerModelColor(FLinearColor(0.05f, 0.9f, 0.72f, 1.0f));
	}

	if (HasAuthority())
	{
		RestoreHealth();
	}
}

void AFPSArenaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AFPSArenaCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AFPSArenaCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AFPSArenaCharacter::Turn);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AFPSArenaCharacter::LookUp);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AFPSArenaCharacter::StartFire);
}

void AFPSArenaCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFPSArenaCharacter, Health);
}

float AFPSArenaCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || !IsAlive())
	{
		return 0.0f;
	}

	const float AppliedDamage = FMath::Min(Health, DamageAmount);
	Health -= AppliedDamage;
	OnRep_Health();
	ClientDamaged();

	if (Health <= 0.0f)
	{
		Die(EventInstigator);
	}

	return AppliedDamage;
}

void AFPSArenaCharacter::RestoreHealth()
{
	if (!HasAuthority())
	{
		return;
	}

	Health = MaxHealth;
	OnRep_Health();
}

void AFPSArenaCharacter::MoveForward(float Value)
{
	if (!FMath::IsNearlyZero(Value) && IsAlive())
	{
		AddMovementInput(GetActorForwardVector(), Value);
	}
}

void AFPSArenaCharacter::MoveRight(float Value)
{
	if (!FMath::IsNearlyZero(Value) && IsAlive())
	{
		AddMovementInput(GetActorRightVector(), Value);
	}
}

void AFPSArenaCharacter::Turn(float Value)
{
	AddControllerYawInput(Value);
}

void AFPSArenaCharacter::LookUp(float Value)
{
	AddControllerPitchInput(Value);
}

void AFPSArenaCharacter::RequestFire()
{
	StartFire();
}

void AFPSArenaCharacter::StartFire()
{
	if (!IsAlive() || !FirstPersonCamera)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastFireTime < FireCooldown)
	{
		return;
	}

	if (!HasAuthority())
	{
		LastFireTime = Now;
	}
	ServerFire();
}

void AFPSArenaCharacter::ServerFire_Implementation()
{
	if (!IsAlive())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastFireTime < FireCooldown)
	{
		return;
	}

	LastFireTime = Now;

	FVector TraceStart = FirstPersonCamera ? FirstPersonCamera->GetComponentLocation() : GetActorLocation();
	FRotator ViewRotation = GetControlRotation();
	if (AController* OwningController = GetController())
	{
		OwningController->GetPlayerViewPoint(TraceStart, ViewRotation);
	}

	const FVector ShootDirection = ViewRotation.Vector();
	const FVector TraceEnd = TraceStart + ShootDirection * FireRange;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(FPSArenaFire), true, this);
	Params.AddIgnoredActor(this);

	GetWorld()->SweepSingleByChannel(Hit, TraceStart, TraceEnd, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(HitSweepRadius), Params);
	const FVector ImpactPoint = Hit.bBlockingHit ? Hit.ImpactPoint : TraceEnd;

	if (AActor* HitActor = Hit.GetActor())
	{
		float DamageToApply = WeaponDamage;
		if (const AEnemyCharacter* HitEnemy = Cast<AEnemyCharacter>(HitActor))
		{
			DamageToApply = HitEnemy->GetMaxHealth() * 0.5f;
		}

		const float AppliedDamage = UGameplayStatics::ApplyPointDamage(HitActor, DamageToApply, ShootDirection, Hit, GetController(), this, nullptr);
		if (HitActor->IsA<AEnemyCharacter>() && AppliedDamage > 0.0f)
		{
			ClientHitConfirmed();
		}
	}

	MulticastFireEffects(TraceStart, ImpactPoint);
}

void AFPSArenaCharacter::ClientHitConfirmed_Implementation()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(PlayerController->GetHUD()))
		{
			ArenaHUD->NotifyHitConfirmed();
		}
	}
}

void AFPSArenaCharacter::ClientKillConfirmed_Implementation()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(PlayerController->GetHUD()))
		{
			ArenaHUD->NotifyKillConfirmed();
		}
	}
}

void AFPSArenaCharacter::ClientDamaged_Implementation()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(PlayerController->GetHUD()))
		{
			ArenaHUD->NotifyPlayerDamaged();
		}
	}
}

void AFPSArenaCharacter::MulticastFireEffects_Implementation(FVector_NetQuantize TraceStart, FVector_NetQuantize TraceEnd)
{
	BP_OnFire(TraceStart, TraceEnd);
#if ENABLE_DRAW_DEBUG
	DrawDebugLine(GetWorld(), TraceStart, TraceEnd, FColor::Yellow, false, 0.06f, 0, 1.5f);
#endif
}

void AFPSArenaCharacter::OnRep_Health()
{
	BP_OnHealthChanged(Health);
}

void AFPSArenaCharacter::ApplyPlayerModelColor(const FLinearColor& Color)
{
	if (PlayerModelMaterial)
	{
		PlayerModelMaterial->SetVectorParameterValue(TEXT("Color"), Color);
		PlayerModelMaterial->SetVectorParameterValue(TEXT("BaseColor"), Color);
	}
}

void AFPSArenaCharacter::Die(AController* KillerController)
{
	if (!HasAuthority())
	{
		return;
	}

	if (AFPSArenaGameMode* ArenaGameMode = GetWorld()->GetAuthGameMode<AFPSArenaGameMode>())
	{
		AController* VictimController = GetController();
		ArenaGameMode->HandlePlayerKilled(VictimController, KillerController);
	}

	GetCharacterMovement()->DisableMovement();
	SetActorEnableCollision(false);
	DetachFromControllerPendingDestroy();
	SetLifeSpan(2.0f);
}
