#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "TPSArenaGameState.generated.h"

UCLASS()
class TPSARENADEMO_API ATPSArenaGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ATPSArenaGameState();
	bool bParkourTest = false; // 仅用于单机跑酷测试。

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetMatchTargets(int32 InTargetScore, int32 InTargetTeamKills);
	void SetWaveNumber(int32 InWaveNumber);
	void SetMatchStarted();
	void ResetRound();
	int32 GetRoundId() const { return RoundId; }
	void AddTeamKill();
	void EndMatch(const FString& InWinnerName);

	UFUNCTION(BlueprintPure, Category = "Arena|Match")
	bool IsMatchStarted() const { return bMatchStarted; }

	UFUNCTION(BlueprintPure, Category = "Arena|Match")
	bool IsMatchEnded() const { return bMatchEnded; }

	UFUNCTION(BlueprintPure, Category = "Arena|Match")
	int32 GetTargetScore() const { return TargetScore; }

	UFUNCTION(BlueprintPure, Category = "Arena|Match")
	int32 GetTargetTeamKills() const { return TargetTeamKills; }

	UFUNCTION(BlueprintPure, Category = "Arena|Match")
	int32 GetTeamKills() const { return TeamKills; }

	UFUNCTION(BlueprintPure, Category = "Arena|Match")
	int32 GetWaveNumber() const { return WaveNumber; }

	UFUNCTION(BlueprintPure, Category = "Arena|Match")
	FString GetWinnerName() const { return WinnerName; }

protected:
	UFUNCTION()
	void OnRep_MatchEnded();

	UFUNCTION(BlueprintImplementableEvent, Category = "Arena|Match")
	void BP_OnMatchEnded();

private:
	UPROPERTY(Replicated)
	int32 RoundId = 1;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena|Match", meta = (AllowPrivateAccess = "true"))
	int32 TargetScore;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena|Match", meta = (AllowPrivateAccess = "true"))
	int32 TargetTeamKills;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena|Match", meta = (AllowPrivateAccess = "true"))
	int32 TeamKills;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena|Match", meta = (AllowPrivateAccess = "true"))
	int32 WaveNumber;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena|Match", meta = (AllowPrivateAccess = "true"))
	bool bMatchStarted;

	UPROPERTY(ReplicatedUsing = OnRep_MatchEnded, BlueprintReadOnly, Category = "Arena|Match", meta = (AllowPrivateAccess = "true"))
	bool bMatchEnded;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena|Match", meta = (AllowPrivateAccess = "true"))
	FString WinnerName;
};
