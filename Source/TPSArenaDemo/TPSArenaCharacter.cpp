#include "TPSArenaCharacter.h"
#include "ArenaPlayerAnim.h"
#include "ArenaTraversal.h"
#include "Engine/SkeletalMesh.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ArenaShotEffect.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnemyCharacter.h"
#include "Engine/StaticMesh.h"
#include "TPSArenaGameMode.h"
#include "TPSArenaHUD.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"

AArenaLoot::AArenaLoot()
{
	bReplicates = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	auto* Box = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Supply"));
	SetRootComponent(Box);
	Box->SetStaticMesh(Cube.Object);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetCanEverAffectNavigation(false);
}

void AArenaLoot::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		bKit = FMath::FRand() < .3f;
		if (!bKit) AmmoType = FMath::RandRange(0,ArenaCase::GunCount-1);
	}
	auto* Box = CastChecked<UStaticMeshComponent>(RootComponent);
	Box->SetRelativeScale3D(bKit ? FVector(.32,.24,.22) : FVector(.34,.18,.15));
	Box->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, bKit ?
		TEXT("/Game/Art/Materials/MI_Enemy.MI_Enemy") : TEXT("/Game/Art/Materials/MI_Ally.MI_Ally")));
}

void AArenaLoot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArenaLoot, bKit);
	DOREPLIFETIME(AArenaLoot, AmmoType);
}

TArray<AArenaLoot*> ATPSArenaCharacter::NearbyLoot() const
{
	constexpr float BulkPickupRange = 400.f;
	TArray<AArenaLoot*> Found;
	if (!IsAlive() || GetCharacterMovement()->MovementMode == MOVE_Custom) return Found;
	const FVector Origin = GetActorLocation();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(ArenaPickup), false, this);
	for (TActorIterator<AArenaLoot> It(GetWorld()); It; ++It)
	{
		if (It->bKit && Kits >= ArenaCase::KitLimit) continue;
		const FVector Target = It->GetActorLocation();
		if (FVector::DistSquared(Origin, Target) <= FMath::Square(BulkPickupRange) &&
			!GetWorld()->LineTraceTestByChannel(Origin, Target, ECC_Visibility, Params))
			Found.Add(*It);
	}
	Found.Sort([Origin](const AArenaLoot& A, const AArenaLoot& B) {
		return FVector::DistSquared(Origin,A.GetActorLocation()) < FVector::DistSquared(Origin,B.GetActorLocation());
	});
	return Found;
}

void ATPSArenaCharacter::EndPickup()
{
	if (PickupHoldTime >= 0.f && Controller && !Controller->IsLookInputIgnored()) ServerPickup(false);
	PickupHoldTime = -1.f;
}

void ATPSArenaCharacter::ServerPickup_Implementation(bool bAll)
{
	for (AArenaLoot* Drop : NearbyLoot())
	{
		if (!bAll && GetDistanceTo(Drop) > PickupRange) break;
		const bool bMedical = Drop->bKit;
		const int32 Slot = Drop->AmmoType;
		if (bMedical && Kits >= ArenaCase::KitLimit) continue;
		if (!bMedical && !CanTakeAmmo(Slot))
		{
			if (!bAll) break;
			continue;
		}
		if (!Drop->Destroy()) continue;
		if (bMedical) ++Kits;
		else TotalAmmo[Slot] += ArenaCase::Guns[Slot].Capacity;
		if (!bAll) break;
	}
}

bool ATPSArenaCharacter::CanTakeAmmo(int32 Slot) const
{
	using namespace ArenaCase;
	if (!TotalAmmo.IsValidIndex(Slot)) return false;
	int32 Free = CaseSize.X*CaseSize.Y - KitSize.X*KitSize.Y;
	for (int32 I=0; I<GunCount; ++I)
	{
		const auto& Spec = Guns[I];
		const int32 Total = Spare(I) + (I==Slot ? Spec.Capacity : 0);
		Free -= Spec.Size.X*Spec.Size.Y + FMath::DivideAndRoundUp(Total,Spec.StackLimit());
	}
	return Free >= 0;
}

ATPSArenaCharacter::ATPSArenaCharacter(const FObjectInitializer& Init)
	: Super(Init.SetDefaultSubobjectClass<UArenaTraversal>(CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	auto* Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("ShoulderArm"));
	ShoulderArm = Arm;
	Arm->CameraLagSpeed = 19.f;
	Arm->CameraLagMaxDistance = 18.f;
	Arm->SetupAttachment(GetCapsuleComponent());
	Arm->SetRelativeLocation(FVector(0, 0, 65));
	Arm->TargetArmLength = 180.f;
	Arm->SocketOffset = FVector(0, 55, 0);
	Arm->bUsePawnControlRotation = true;

	ShoulderCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ShoulderCamera"));
	ShoulderCamera->SetupAttachment(Arm, USpringArmComponent::SocketName);
	ShoulderCamera->SetFieldOfView(80.f);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> PlayerBody(TEXT("/Game/Art/Player/SK_Player"));
	GetMesh()->SetSkeletalMesh(PlayerBody.Object);
	GetMesh()->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCanEverAffectNavigation(false);
	GetMesh()->SetAnimInstanceClass(UArenaPlayerAnim::StaticClass());
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Rifle(TEXT("/Game/Art/Weapons/SM_blaster_p"));

	WorldWeapon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WorldWeapon"));
	WorldWeapon->SetupAttachment(GetMesh(), TEXT("R_Hand"));
	WorldWeapon->SetStaticMesh(Rifle.Object);
	WorldWeapon->SetRelativeLocation(FVector(0, 8, 7));
	// 即使角色不在画面里，服务器也要更新手部挂点。
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	WorldWeapon->SetAbsolute(false, true, true);
	WorldWeapon->SetWorldScale3D(FVector(0.8f));
	WorldWeapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WorldWeapon->SetCanEverAffectNavigation(false);
	// 所有武器共用原枪的挂点和枪口位置。
	for (const auto& Spec : ArenaCase::Guns)
	{
		ConstructorHelpers::FObjectFinder<UStaticMesh> Skin(*FString::Printf(TEXT("/Game/Art/Weapons/SM_blaster_%c"), Spec.AssetId));
		CaseWeapons.Add(Skin.Object);
		Magazines.Add(Spec.Capacity);
		TotalAmmo.Add(Spec.Capacity + Spec.StackLimit());
	}
	WeaponSkin = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CaseWeapon"));
	WeaponSkin->SetupAttachment(WorldWeapon);
	WeaponSkin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponSkin->SetCanEverAffectNavigation(false);

	GetCharacterMovement()->MaxWalkSpeed = 650.0f;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(58.f);
	GetCharacterMovement()->MaxWalkSpeedCrouched = 250.f;
	GetCharacterMovement()->JumpZVelocity = 505.f;
	GetCharacterMovement()->AirControl = .45f;

	MaxHealth = 100.0f;
	Health = MaxHealth;
	FireRange = 10000.0f;
	HitSweepRadius = 35.0f;
}

void ATPSArenaCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		RestoreHealth();
	}
}

void ATPSArenaCharacter::ServerSetAim_Implementation(bool bHeld)
{
	bAimHeld = bHeld && IsAlive();
}

static constexpr float ReloadDuration = 1.4f;

float ATPSArenaCharacter::WeaponBlend() const
{
	const float T = WeaponPhase();
	return FMath::SmoothStep(0.f,.15f,T) * (1.f-FMath::SmoothStep(.80f,1.f,T));
}

void ATPSArenaCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const bool bTraversing = GetCharacterMovement()->MovementMode == MOVE_Custom;
	Recoil = FMath::FInterpTo(Recoil, 0.f, DeltaSeconds, 15.f);
	ReloadPhase = bReloading ? FMath::Min(1.f, ReloadPhase + DeltaSeconds / ReloadDuration) : 0.f;
	EquipPhase = (bTraversing || bReloading) ? 1.f : FMath::Min(1.f, EquipPhase + DeltaSeconds / .65f);

	// 手放低时切换武器模型。
	if (VisibleSlot != Equipped && EquipPhase >= .34f) ApplyWeapon();
	WorldWeapon->SetHiddenInGame(bTraversing || VisibleSlot != 0);
	WeaponSkin->SetHiddenInGame(bTraversing || VisibleSlot == 0);

	if (auto* PC = Cast<APlayerController>(GetController()); PC && PC->IsLocalController())
	{
		UpdateLocalInput(*PC, DeltaSeconds, bTraversing);
	}
	if (IsLocallyControlled() || HasAuthority())
	{
		UpdateShoulderView(DeltaSeconds, bTraversing);
	}

	FQuat Orientation = GetBaseAimRotation().Quaternion() * FRotator(0, 90, 0).Quaternion();
	const float Blend = WeaponBlend();
	if (!bTraversing && Blend > 0.f)
	{
		const FQuat Grip = GetMesh()->GetSocketQuaternion(TEXT("R_Hand")) * FRotator(0, 180, 0).Quaternion();
		Orientation = FQuat::Slerp(Orientation, Grip, Blend);
	}
	WorldWeapon->SetWorldRotation(Orientation);
}

void ATPSArenaCharacter::UpdateLocalInput(APlayerController& PC, float DeltaSeconds, bool bTraversing)
{
	const bool bInputBlocked = PC.IsLookInputIgnored() || !IsAlive();
	if (bTraversing || bInputBlocked || !PC.IsInputKeyDown(EKeys::LeftMouseButton))
	{
		bTriggerHeld = false;
	}
	if (bTriggerHeld) StartFire();

	if (bTraversing || bInputBlocked)
	{
		PickupHoldTime = -1.f;
	}
	else if (PickupHoldTime >= 0.f)
	{
		PickupHoldTime += DeltaSeconds;
		if (PickupHoldTime >= .5f)
		{
			PickupHoldTime = -1.f;
			ServerPickup(true);
		}
	}

	// 菜单可能截获松键事件。
	const bool bWantsAim = !bInputBlocked && PC.IsInputKeyDown(EKeys::RightMouseButton);
	if (bWantsAim != bAimHeld)
	{
		bAimHeld = bWantsAim;
		if (!HasAuthority()) ServerSetAim(bWantsAim);
	}
}

void ATPSArenaCharacter::UpdateShoulderView(float DeltaSeconds, bool bTraversing)
{
	auto* Movement = GetCharacterMovement();
	const auto* Defaults = GetClass()->GetDefaultObject<ATPSArenaCharacter>()->GetCharacterMovement();
	const bool bAiming = bAimHeld && !bTraversing && IsAlive();
	Movement->MaxWalkSpeed = Defaults->MaxWalkSpeed * (bAiming ? .5f : 1.f);
	Movement->MaxWalkSpeedCrouched = Defaults->MaxWalkSpeedCrouched * (bAiming ? .65f : 1.f);

	float ArmLength = bAiming ? 110.f : 180.f;
	float FieldOfView = bAiming ? 60.f : 80.f;
	float Speed = (bAiming || AimAlpha > .01f) ? 16.f : 7.f;
	if (bTraversing)
	{
		const bool bOnLedge = Movement->CustomMovementMode == UArenaTraversal::Hang ||
			Movement->CustomMovementMode == UArenaTraversal::Climb;
		ArmLength = bOnLedge ? 248.f : 218.f;
		FieldOfView = bOnLedge ? 84.f : 87.f;
		Speed = 10.f;
	}

	const float Alpha = 1.f - FMath::Exp(-DeltaSeconds * Speed);
	AimAlpha = FMath::Lerp(AimAlpha, bAiming ? 1.f : 0.f, Alpha);
	ShoulderArm->TargetArmLength = FMath::Lerp(ShoulderArm->TargetArmLength, ArmLength, Alpha);
	ShoulderCamera->SetFieldOfView(FMath::Lerp(ShoulderCamera->FieldOfView, FieldOfView, Alpha));
	ShoulderArm->bEnableCameraLag = bTraversing;
}

void ATPSArenaCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);
	// 后坐力只影响画面，命中检测仍用控制器朝向。
	if (!IsLocallyControlled() || !IsAlive()) return;
	const float T = (GetWorld()->GetTimeSeconds() - ShotTime) / .135f;
	if (T < 0.f || T >= 1.f) return;
	const float Kick = ShotKick * FMath::Sin(T * PI * 1.65f) * FMath::Square(1.f - T);
	OutResult.Rotation.Pitch += 1.35f * Kick;
	OutResult.Rotation.Yaw += ShotSide * .28f * Kick;
	OutResult.Rotation.Roll += ShotSide * .42f * Kick;
}

void ATPSArenaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ATPSArenaCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ATPSArenaCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ATPSArenaCharacter::Turn);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ATPSArenaCharacter::LookUp);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &ATPSArenaCharacter::PressFire);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Released, this, &ATPSArenaCharacter::ReleaseFire);
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ATPSArenaCharacter::Parkour);
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Released, static_cast<ACharacter*>(this), &ACharacter::StopJumping);
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &ATPSArenaCharacter::Duck);
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Released, this, &ATPSArenaCharacter::Stand);
	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &ATPSArenaCharacter::BeginPickup);
	PlayerInputComponent->BindKey(EKeys::E, IE_Released, this, &ATPSArenaCharacter::EndPickup);
}

void ATPSArenaCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATPSArenaCharacter, Health);
	DOREPLIFETIME(ATPSArenaCharacter, Equipped);
	DOREPLIFETIME_CONDITION(ATPSArenaCharacter, Kits, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ATPSArenaCharacter, Magazines, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ATPSArenaCharacter, TotalAmmo, COND_OwnerOnly);
	DOREPLIFETIME(ATPSArenaCharacter, bReloading);
}

void ATPSArenaCharacter::ServerReload_Implementation()
{
	if (!IsAlive() || bReloading || Loaded()>=Gun().Capacity || !Spare() ||
		GetCharacterMovement()->MovementMode==MOVE_Custom) return;
	bReloading = true;
	GetWorldTimerManager().SetTimer(ReloadTimer,this,&ATPSArenaCharacter::FinishReload,ReloadDuration,false);
}

void ATPSArenaCharacter::FinishReload()
{
	bReloading = false;
	if (!IsAlive()) return;
	// 换弹只调整弹匣里的数量，开火才扣总弹量。
	Magazines[Equipped] = FMath::Min(Gun().Capacity, TotalAmmo[Equipped]);
	ForceNetUpdate();
}

void ATPSArenaCharacter::ApplyWeapon()
{
	if (!CaseWeapons.IsValidIndex(Equipped) || !CaseWeapons[Equipped]) return;
	VisibleSlot = Equipped;
	auto* Skin = CaseWeapons[Equipped].Get();
	const FBox Bounds = Skin->GetBoundingBox();
	const float Scale = FMath::Min(1.,86./Bounds.GetSize().Y);
	WeaponSkin->SetStaticMesh(Equipped ? Skin : nullptr);
	WeaponSkin->SetRelativeScale3D(FVector(Scale));
	WeaponSkin->SetRelativeLocation(FVector(0,-Bounds.GetCenter().Y*Scale,0));
}

void ATPSArenaCharacter::ServerUseItem_Implementation(uint8 Slot)
{
	if (!IsAlive() || GetCharacterMovement()->MovementMode == MOVE_Custom) return;
	if (Slot == CaseWeapons.Num() && Kits && Health < MaxHealth)
	{
		--Kits;
		Health = FMath::Min(MaxHealth, Health+40.f);
		OnRep_Health();
	}
	else if (Slot != Equipped && CaseWeapons.IsValidIndex(Slot) && CaseWeapons[Slot])
	{
		GetWorldTimerManager().ClearTimer(ReloadTimer);
		bReloading = false;
		Equipped = Slot;
		BeginEquip();
	}
}

float ATPSArenaCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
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

void ATPSArenaCharacter::RestoreHealth()
{
	if (!HasAuthority())
	{
		return;
	}

	Health = MaxHealth;
	OnRep_Health();
}

void ATPSArenaCharacter::MoveForward(float Value)
{
	if (!FMath::IsNearlyZero(Value) && IsAlive())
	{
		AddMovementInput(GetActorForwardVector(), Value);
	}
}

void ATPSArenaCharacter::MoveRight(float Value)
{
	if (!FMath::IsNearlyZero(Value) && IsAlive())
	{
		AddMovementInput(GetActorRightVector(), Value);
	}
}

void ATPSArenaCharacter::Turn(float Value)
{
	if (GetCharacterMovement()->MovementMode != MOVE_Custom) AddControllerYawInput(Value);
}

void ATPSArenaCharacter::LookUp(float Value)
{
	AddControllerPitchInput(Value);
}

void ATPSArenaCharacter::RequestFire()
{
	StartFire();
}

void ATPSArenaCharacter::StartFire()
{
	if (!IsAlive() || !ShoulderCamera || GetCharacterMovement()->MovementMode == MOVE_Custom)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (bReloading || !Loaded() || Now < NextShotTime)
	{
		return;
	}

	if (auto* PC = Cast<APlayerController>(GetController()))
	{
		if (auto* HUD = Cast<ATPSArenaHUD>(PC->GetHUD()))
		{
			if (HUD->IsMenuVisible()) return;
			HUD->NotifyFired();
		}
	}
	if (!HasAuthority()) NextShotTime = Now + Gun().Interval;
	ShotTime = Now;
	ShotSide = FMath::FRandRange(-1.f, 1.f);
	ShotKick = Recoil = Gun().Kick;
	ServerFire(Equipped);
}

void ATPSArenaCharacter::ServerFire_Implementation(uint8 Slot)
{
	if (!IsAlive() || GetCharacterMovement()->MovementMode == MOVE_Custom)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Slot != Equipped || bReloading || !Loaded() || Now < NextShotTime)
	{
		return;
	}

	NextShotTime = Now + Gun().Interval;
	EquipPhase = 1.f;
	WorldWeapon->SetWorldRotation(GetBaseAimRotation().Quaternion() * FRotator(0,90,0).Quaternion());
	--Magazines[Equipped];
	--TotalAmmo[Equipped];

	// 远端玩家也用服务器做过碰撞修正的肩视镜头。
	const FVector TraceStart = ShoulderCamera->GetComponentLocation();
	const FVector Forward = GetControlRotation().Vector();
	const FVector TraceEnd = TraceStart + Forward * FireRange;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(TPSArenaFire), true, this);
	Params.AddIgnoredActor(this);

	// 从角色所在的深度开始扫掠，避免扫到身后的掩体。
	const FVector AimStart = TraceStart + Forward * FMath::Max(0.0, FVector::DotProduct(GetActorLocation() - TraceStart, Forward));
	GetWorld()->SweepSingleByChannel(Hit, AimStart, TraceEnd, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(HitSweepRadius), Params);
	const FVector AimPoint = Hit.bBlockingHit ? Hit.ImpactPoint : TraceEnd;
	const FVector Muzzle = WorldWeapon->GetComponentTransform().TransformPosition(FVector(0, -42, 5));
	const FVector ShootDirection = (AimPoint - Muzzle).GetSafeNormal();
	FHitResult Obstruction;
	// 再检查角色到枪口之间是否有薄墙。
	if (GetWorld()->LineTraceSingleByChannel(Obstruction, GetActorLocation(), Muzzle, ECC_Visibility, Params) ||
		GetWorld()->LineTraceSingleByChannel(Obstruction, Muzzle, AimPoint, ECC_Visibility, Params))
	{
		Hit = Obstruction;
	}
	const FVector ImpactPoint = Hit.bBlockingHit ? Hit.ImpactPoint : AimPoint;

	if (AActor* HitActor = Hit.GetActor())
	{
		const float AppliedDamage = UGameplayStatics::ApplyPointDamage(HitActor, Gun().Damage, ShootDirection, Hit, GetController(), this, nullptr);
		if (HitActor->IsA<AEnemyCharacter>() && AppliedDamage > 0.0f)
		{
			ClientHitConfirmed();
		}
	}

	MulticastFireEffects(Muzzle, ImpactPoint, Hit.bBlockingHit, Hit.ImpactNormal);
}

void ATPSArenaCharacter::ClientHitConfirmed_Implementation()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (ATPSArenaHUD* ArenaHUD = Cast<ATPSArenaHUD>(PlayerController->GetHUD()))
		{
			ArenaHUD->NotifyHitConfirmed();
		}
	}
}

void ATPSArenaCharacter::ClientKillConfirmed_Implementation()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (ATPSArenaHUD* ArenaHUD = Cast<ATPSArenaHUD>(PlayerController->GetHUD()))
		{
			ArenaHUD->NotifyKillConfirmed();
		}
	}
}

void ATPSArenaCharacter::ClientDamaged_Implementation()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (ATPSArenaHUD* ArenaHUD = Cast<ATPSArenaHUD>(PlayerController->GetHUD()))
		{
			ArenaHUD->NotifyPlayerDamaged();
		}
	}
}

void ATPSArenaCharacter::MulticastFireEffects_Implementation(FVector_NetQuantize TraceStart, FVector_NetQuantize TraceEnd,
	bool bImpact, FVector_NetQuantizeNormal Normal)
{
	EquipPhase = 1.f;
	if (VisibleSlot != Equipped) ApplyWeapon();
	if (!IsLocallyControlled()) Recoil = Gun().Kick;
	BP_OnFire(TraceStart, TraceEnd);
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FVector Muzzle = WorldWeapon->GetComponentTransform().TransformPosition(FVector(0, -42, 5));
	const FVector Flash = Equipped && WeaponSkin->GetStaticMesh()
		? WeaponSkin->GetComponentTransform().TransformPosition(FVector(0,WeaponSkin->GetStaticMesh()->GetBoundingBox().Min.Y,5))
		: Muzzle;
	if (AArenaShotEffect* Effect = GetWorld()->SpawnActor<AArenaShotEffect>(Flash, FRotator::ZeroRotator))
	{
		Effect->ShowShot(Muzzle, TraceEnd, bImpact, Normal);
	}
}

void ATPSArenaCharacter::OnRep_Health()
{
	BP_OnHealthChanged(Health);
}

void ATPSArenaCharacter::Die(AController* KillerController)
{
	if (!HasAuthority())
	{
		return;
	}

	if (ATPSArenaGameMode* ArenaGameMode = GetWorld()->GetAuthGameMode<ATPSArenaGameMode>())
	{
		AController* VictimController = GetController();
		ArenaGameMode->HandlePlayerKilled(VictimController, KillerController);
	}

	GetCharacterMovement()->DisableMovement();
	SetActorEnableCollision(false);
	DetachFromControllerPendingDestroy();
	SetLifeSpan(2.0f);
}
