#include "FPSArenaCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ArenaShotEffect.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnemyCharacter.h"
#include "Engine/StaticMesh.h"
#include "FPSArenaGameMode.h"
#include "FPSArenaHUD.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AFPSArenaCharacter::AFPSArenaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
	FirstPersonCamera->bUsePawnControlRotation = true;

	Visual.Configure(GetMesh(), GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), true);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Rifle(TEXT("/Game/Art/Weapons/SM_blaster_p"));
	ViewWeapon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ViewWeapon"));
	ViewWeapon->SetupAttachment(FirstPersonCamera);
	ViewWeapon->SetStaticMesh(Rifle.Object);
	ViewWeapon->SetOnlyOwnerSee(true);
	ViewWeapon->SetCastShadow(false);
	ViewWeapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ViewWeapon->SetCanEverAffectNavigation(false);
	ViewWeapon->SetRelativeScale3D(FVector(0.56f));
	ViewWeapon->SetRelativeLocation(FVector(39, 16, -13));
	ViewWeapon->SetRelativeRotation(FRotator(0, 90, 0));

	WorldWeapon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WorldWeapon"));
	WorldWeapon->SetupAttachment(GetMesh(), TEXT("Palm2_R"));
	WorldWeapon->SetStaticMesh(Rifle.Object);
	WorldWeapon->SetOwnerNoSee(true);
	WorldWeapon->SetAbsolute(false, true, true);
	WorldWeapon->SetWorldScale3D(FVector(0.8f));
	WorldWeapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WorldWeapon->SetCanEverAffectNavigation(false);

	GetCharacterMovement()->MaxWalkSpeed = 650.0f;

	MaxHealth = 100.0f;
	Health = MaxHealth;
	WeaponDamage = 35.0f;
	FireRange = 10000.0f;
	FireCooldown = 0.18f;
	HitSweepRadius = 35.0f;
	LastFireTime = -FireCooldown;
}

void AFPSArenaCharacter::BeginPlay()
{
	Super::BeginPlay();

	Visual.Update(GetMesh(), IsAlive(), false, GetWorld()->GetTimeSeconds());

	if (HasAuthority())
	{
		RestoreHealth();
	}
}

void AFPSArenaCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Speed = GetVelocity().Size2D();
	Visual.Update(GetMesh(), IsAlive(), Speed > 10.f, GetWorld()->GetTimeSeconds());
	const FRotator Aim = GetBaseAimRotation();
	WorldWeapon->SetWorldRotation(Aim.Quaternion() * FRotator(0,90,0).Quaternion());
	if (IsLocallyControlled())
	{
		const float Stride = FMath::Clamp(Speed / 650.f, 0.f, 1.f);
		BobPhase = FMath::Fmod(BobPhase + DeltaSeconds * 11.f * Stride, 2.f * PI);
		Recoil = FMath::FInterpTo(Recoil, 0.f, DeltaSeconds, 15.f);
		ViewWeapon->SetRelativeLocation(FVector(39.f - 4.f * Recoil, 16.f + Stride * FMath::Sin(BobPhase),
			-13.f + 0.72f * Stride * FMath::Cos(2.f * BobPhase)));
		ViewWeapon->SetRelativeRotation(FRotator(3.5f * Recoil, 0, 0).Quaternion() * FRotator(0,90,0).Quaternion());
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
	if (auto* PC = Cast<APlayerController>(GetController()))
	{
		if (auto* HUD = Cast<AFPSArenaHUD>(PC->GetHUD()))
		{
			if (HUD->IsMenuVisible()) return;
			HUD->NotifyFired();
		}
	}
	Recoil = 1.f;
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

	MulticastFireEffects(TraceStart, ImpactPoint, Hit.bBlockingHit, Hit.ImpactNormal);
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

void AFPSArenaCharacter::MulticastFireEffects_Implementation(FVector_NetQuantize TraceStart, FVector_NetQuantize TraceEnd,
	bool bImpact, FVector_NetQuantizeNormal Normal)
{
	BP_OnFire(TraceStart, TraceEnd);
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const UStaticMeshComponent* Weapon = IsLocallyControlled() ? ViewWeapon : WorldWeapon;
	const FVector Muzzle = Weapon->GetComponentTransform().TransformPosition(FVector(0, -42, 5));
	if (AArenaShotEffect* Effect = GetWorld()->SpawnActor<AArenaShotEffect>(Muzzle, FRotator::ZeroRotator))
	{
		Effect->ShowShot(Muzzle, TraceEnd, bImpact, Normal);
	}
}

void AFPSArenaCharacter::OnRep_Health()
{
	BP_OnHealthChanged(Health);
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
