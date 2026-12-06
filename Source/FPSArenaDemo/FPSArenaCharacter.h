#pragma once

#include "CoreMinimal.h"
#include "ArenaRobotVisual.h"
#include "GameFramework/Character.h"
#include "FPSArenaCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;

UCLASS()
class FPSARENADEMO_API AFPSArenaCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AFPSArenaCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Health")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Health")
	bool IsAlive() const { return Health > 0.0f; }

	UFUNCTION(BlueprintCallable, Category = "FPS Arena|Health")
	void RestoreHealth();

	UFUNCTION(BlueprintCallable, Category = "FPS Arena|Weapon")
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
	void ServerFire();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastFireEffects(FVector_NetQuantize TraceStart, FVector_NetQuantize TraceEnd, bool bImpact, FVector_NetQuantizeNormal Normal);

	UFUNCTION(Client, Unreliable)
	void ClientHitConfirmed();

	UFUNCTION()
	void OnRep_Health();

	UFUNCTION(BlueprintImplementableEvent, Category = "FPS Arena|Health")
	void BP_OnHealthChanged(float NewHealth);

	UFUNCTION(BlueprintImplementableEvent, Category = "FPS Arena|Weapon")
	void BP_OnFire(FVector TraceStart, FVector TraceEnd);

	void Die(AController* KillerController);


private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FPS Arena|Camera", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCamera;

	UPROPERTY() FArenaRobotVisual Visual;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ViewWeapon;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> WorldWeapon;
	float Recoil = 0.f;
	float BobPhase = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS Arena|Weapon", meta = (AllowPrivateAccess = "true"))
	float WeaponDamage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS Arena|Weapon", meta = (AllowPrivateAccess = "true"))
	float FireRange;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS Arena|Weapon", meta = (AllowPrivateAccess = "true"))
	float FireCooldown;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS Arena|Weapon", meta = (AllowPrivateAccess = "true"))
	float HitSweepRadius;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS Arena|Health", meta = (AllowPrivateAccess = "true"))
	float MaxHealth;

	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "FPS Arena|Health", meta = (AllowPrivateAccess = "true"))
	float Health;

	float LastFireTime;
};
