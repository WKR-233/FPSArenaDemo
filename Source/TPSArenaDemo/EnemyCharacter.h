#pragma once

#include "CoreMinimal.h"
#include "ArenaRobotVisual.h"
#include "EnemySquadManager.h"
#include "GameFramework/Character.h"
#include "EnemyCharacter.generated.h"

class UMaterialInterface;

UCLASS()
class TPSARENADEMO_API AEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Arena|Enemy")
	bool IsAlive() const { return Health > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Arena|Enemy")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Arena|Enemy")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Arena|Enemy")
	float GetHealthRatio() const { return MaxHealth <= 0.0f ? 0.0f : Health / MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Arena|Enemy")
	int32 GetScoreValue() const { return ScoreValue; }

	UFUNCTION(BlueprintPure, Category = "Arena|Enemy")
	FString GetTacticLabel() const;

	FVector GetHealthCaptionLocation() const { return GetActorTransform().TransformPosition(FVector(0,0,120)); }

	UFUNCTION(BlueprintPure, Category = "Arena|Enemy")
	EEnemyTacticAction GetCurrentTactic() const { return CurrentTactic; }

	UFUNCTION(BlueprintPure, Category = "Arena|Enemy")
	float GetAttackRange() const { return AttackRange; }

	UFUNCTION(BlueprintCallable, Category = "Arena|Enemy")
	bool TryAttack(AActor* TargetActor);

	void SetCurrentTactic(EEnemyTacticAction NewTactic);
	void DisableForMatchEnd();

protected:
	UFUNCTION()
	void OnRep_Health();

	UFUNCTION(BlueprintImplementableEvent, Category = "Arena|Enemy")
	void BP_OnHealthChanged(float NewHealth);

	UFUNCTION(BlueprintImplementableEvent, Category = "Arena|Enemy")
	void BP_OnAttack(AActor* TargetActor);

	UFUNCTION(BlueprintImplementableEvent, Category = "Arena|Enemy")
	void BP_OnDeath();

	void Die(AController* KillerController);
	void StartHitFlash();
	void UpdateHitFlash();
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastStrike();
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastFlinch(FVector_NetQuantizeNormal Direction);

private:
	UPROPERTY() FArenaRobotVisual Visual;
	UPROPERTY() TObjectPtr<UMaterialInterface> FlashMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> HitTint;
	UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInterface>> SavedMaterials;


	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	float MaxHealth;

	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	float Health;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	EEnemyTacticAction CurrentTactic;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	float AttackDamage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	float AttackRange;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	float AttackCooldown;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	int32 ScoreValue;

	float LastAttackTime;
	float LastHitFlashTime;
	float HitFlashDuration;
	float FlinchStart = -1.f;
	FVector FlinchAxis = FVector::ZeroVector;
};
