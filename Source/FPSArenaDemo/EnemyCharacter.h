#pragma once

#include "CoreMinimal.h"
#include "ArenaRobotVisual.h"
#include "EnemySquadManager.h"
#include "GameFramework/Character.h"
#include "EnemyCharacter.generated.h"

class UMaterialInterface;
class UTextRenderComponent;

UCLASS()
class FPSARENADEMO_API AEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Enemy")
	bool IsAlive() const { return Health > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Enemy")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Enemy")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Enemy")
	float GetHealthRatio() const { return MaxHealth <= 0.0f ? 0.0f : Health / MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Enemy")
	int32 GetScoreValue() const { return ScoreValue; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Enemy")
	FString GetTacticLabel() const;

	FText GetHealthCaption() const;
	FVector GetHealthCaptionLocation() const;

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Enemy")
	EEnemyTacticAction GetCurrentTactic() const { return CurrentTactic; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Enemy")
	float GetAttackRange() const { return AttackRange; }

	UFUNCTION(BlueprintCallable, Category = "FPS Arena|Enemy")
	bool TryAttack(AActor* TargetActor);

	void SetCurrentTactic(EEnemyTacticAction NewTactic);
	void DisableForMatchEnd();

protected:
	UFUNCTION()
	void OnRep_Health();

	UFUNCTION()
	void OnRep_CurrentTactic();

	UFUNCTION(BlueprintImplementableEvent, Category = "FPS Arena|Enemy")
	void BP_OnHealthChanged(float NewHealth);

	UFUNCTION(BlueprintImplementableEvent, Category = "FPS Arena|Enemy")
	void BP_OnAttack(AActor* TargetActor);

	UFUNCTION(BlueprintImplementableEvent, Category = "FPS Arena|Enemy")
	void BP_OnDeath();

	void Die(AController* KillerController);
	void UpdateHealthText();
	void FaceHealthTextToLocalCamera();
	void StartHitFlash();
	void UpdateHitFlash();
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastStrike();

private:
	UPROPERTY() FArenaRobotVisual Visual;
	UPROPERTY() TObjectPtr<UMaterialInterface> FlashMaterial;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> HealthText;


	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	float MaxHealth;

	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "FPS Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	float Health;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentTactic, BlueprintReadOnly, Category = "FPS Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	EEnemyTacticAction CurrentTactic;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	float AttackDamage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	float AttackRange;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	float AttackCooldown;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS Arena|Enemy", meta = (AllowPrivateAccess = "true"))
	int32 ScoreValue;

	float LastAttackTime;
	float LastHitFlashTime;
	float HitFlashDuration;
};
