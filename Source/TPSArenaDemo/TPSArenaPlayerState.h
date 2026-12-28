#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "TPSArenaPlayerState.generated.h"

UCLASS()
class TPSARENADEMO_API ATPSArenaPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ATPSArenaPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void AddKill(int32 ScoreAward);
	void AddDeath();
	void ResetArenaStats();

	UFUNCTION(BlueprintPure, Category = "Arena|Score")
	int32 GetKillCount() const { return KillCount; }

	UFUNCTION(BlueprintPure, Category = "Arena|Score")
	int32 GetDeathCount() const { return DeathCount; }

private:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena|Score", meta = (AllowPrivateAccess = "true"))
	int32 KillCount;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena|Score", meta = (AllowPrivateAccess = "true"))
	int32 DeathCount;
};
