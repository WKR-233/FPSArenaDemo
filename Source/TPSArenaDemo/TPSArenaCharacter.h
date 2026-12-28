#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ArenaCase.h"
#include "TPSArenaCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;

UCLASS()
class AArenaLoot : public AActor
{
	GENERATED_BODY()
public:
	AArenaLoot();
	UPROPERTY(Replicated) bool bKit = false;
	UPROPERTY(Replicated) uint8 AmmoType = 0;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
};

UCLASS()
class TPSARENADEMO_API ATPSArenaCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ATPSArenaCharacter(const FObjectInitializer& Init);
	float GetWeaponKick() const { return Recoil; }
	float GetFireRange() const { return FireRange; }
	float GetAimAlpha() const { return AimAlpha; }
	uint8 EquippedItem() const { return Equipped; }
	const FArenaGun& Gun() const { return ArenaCase::Guns[Equipped]; }
	bool CanTakeAmmo(int32 Slot) const;
	int32 Loaded() const { return Magazines.IsValidIndex(Equipped) ? Magazines[Equipped] : 0; }
	int32 Spare(int32 Slot) const
	{
		return TotalAmmo.IsValidIndex(Slot) && Magazines.IsValidIndex(Slot)
			? FMath::Max(0, TotalAmmo[Slot] - Magazines[Slot]) : 0;
	}
	int32 Spare() const { return Spare(Equipped); }
	bool IsReloading() const { return bReloading; }
	float WeaponPhase() const { return bReloading ? ReloadPhase : EquipPhase; }
	float WeaponBlend() const;
	UFUNCTION(Server, Reliable)
	void ServerReload();
	uint8 KitCount() const { return Kits; }
	TArray<AArenaLoot*> NearbyLoot() const;
	static constexpr float PickupRange = 200.f;
	void BeginPickup() { PickupHoldTime = 0.f; }
	void EndPickup();
	UFUNCTION(Server, Reliable)
	void ServerPickup(bool bAll);
	UFUNCTION(Server, Reliable)
	void ServerUseItem(uint8 Slot);

	virtual void Tick(float DeltaSeconds) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Arena|Health")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Arena|Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Arena|Health")
	bool IsAlive() const { return Health > 0.0f; }

	UFUNCTION(BlueprintCallable, Category = "Arena|Health")
	void RestoreHealth();

	UFUNCTION(BlueprintCallable, Category = "Arena|Weapon")
	void RequestFire();

	UFUNCTION(Client, Unreliable)
	void ClientKillConfirmed();

	UFUNCTION(Client, Unreliable)
	void ClientDamaged();

protected:
	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void StartFire();

	UFUNCTION(Server, Reliable)
	void ServerFire(uint8 Slot);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastFireEffects(FVector_NetQuantize TraceStart, FVector_NetQuantize TraceEnd, bool bImpact, FVector_NetQuantizeNormal Normal);

	UFUNCTION(Client, Unreliable)
	void ClientHitConfirmed();

	UFUNCTION()
	void OnRep_Health();

	UFUNCTION(BlueprintImplementableEvent, Category = "Arena|Health")
	void BP_OnHealthChanged(float NewHealth);

	UFUNCTION(BlueprintImplementableEvent, Category = "Arena|Weapon")
	void BP_OnFire(FVector TraceStart, FVector TraceEnd);

	void Die(AController* KillerController);

private:
	UPROPERTY(Replicated) TArray<int32> Magazines;
	UPROPERTY(Replicated) TArray<int32> TotalAmmo; // 总弹量包含弹匣里的子弹。
	UPROPERTY(Replicated) bool bReloading = false;
	FTimerHandle ReloadTimer;
	void FinishReload();
	void PressFire() { bTriggerHeld = true; StartFire(); }
	void ReleaseFire() { bTriggerHeld = false; }
	bool bTriggerHeld = false;
	float ShotKick = 1.f;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> CaseWeapons;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> WeaponSkin;
	UPROPERTY(ReplicatedUsing=BeginEquip) uint8 Equipped = 0;
	uint8 VisibleSlot = 0;
	float EquipPhase = 1.f, ReloadPhase = 0.f;
	UFUNCTION() void BeginEquip() { EquipPhase = 0.f; }
	UPROPERTY(Replicated) uint8 Kits = 2;
	float PickupHoldTime = -1.f;
	void UpdateLocalInput(APlayerController& PC, float DeltaSeconds, bool bTraversing);
	void UpdateShoulderView(float DeltaSeconds, bool bTraversing);
	void ApplyWeapon();
	bool bAimHeld = false;
	float AimAlpha = 0.f;
	UFUNCTION(Server, Reliable)
	void ServerSetAim(bool bHeld);

	void Parkour();
	void Duck();
	void Stand() { UnCrouch(); }
	UFUNCTION(Server, Reliable)
	void ServerParkour(bool bDrop);
	UFUNCTION(Client, Reliable)
	void ClientTraverse(FVector Edge, FVector Normal, uint8 Mode);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena|Camera", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* ShoulderCamera;
	UPROPERTY() TObjectPtr<class USpringArmComponent> ShoulderArm;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> WorldWeapon;
	float Recoil = 0.f;
	float ShotTime = -1.f;
	float ShotSide = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arena|Weapon", meta = (AllowPrivateAccess = "true"))
	float FireRange;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arena|Weapon", meta = (AllowPrivateAccess = "true"))
	float HitSweepRadius;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arena|Health", meta = (AllowPrivateAccess = "true"))
	float MaxHealth;

	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "Arena|Health", meta = (AllowPrivateAccess = "true"))
	float Health;

	float NextShotTime = 0.f;
};
