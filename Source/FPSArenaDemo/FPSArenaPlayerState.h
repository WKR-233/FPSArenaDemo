#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "FPSArenaPlayerState.generated.h"

UCLASS()
class FPSARENADEMO_API AFPSArenaPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AFPSArenaPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void AddKill(int32 ScoreAward);
	void AddDeath();
	void ResetArenaStats();

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Score")
	int32 GetKillCount() const { return KillCount; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Score")
	int32 GetDeathCount() const { return DeathCount; }

private:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "FPS Arena|Score", meta = (AllowPrivateAccess = "true"))
	int32 KillCount;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "FPS Arena|Score", meta = (AllowPrivateAccess = "true"))
	int32 DeathCount;
};
