#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "FPSArenaGameState.generated.h"

UCLASS()
class FPSARENADEMO_API AFPSArenaGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AFPSArenaGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetMatchTargets(int32 InTargetScore, int32 InTargetTeamKills);
	void SetWaveNumber(int32 InWaveNumber);
	void SetMatchStarted();
	void ResetRound();
	int32 GetRoundId() const { return RoundId; }
	void AddTeamKill();
	void EndMatch(const FString& InWinnerName);

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Match")
	bool IsMatchStarted() const { return bMatchStarted; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Match")
	bool IsMatchEnded() const { return bMatchEnded; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Match")
	int32 GetTargetScore() const { return TargetScore; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Match")
	int32 GetTargetTeamKills() const { return TargetTeamKills; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Match")
	int32 GetTeamKills() const { return TeamKills; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Match")
	int32 GetWaveNumber() const { return WaveNumber; }

	UFUNCTION(BlueprintPure, Category = "FPS Arena|Match")
	FString GetWinnerName() const { return WinnerName; }

protected:
	UFUNCTION()
	void OnRep_MatchEnded();

	UFUNCTION(BlueprintImplementableEvent, Category = "FPS Arena|Match")
	void BP_OnMatchEnded();

private:
	UPROPERTY(Replicated)
	int32 RoundId = 1;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "FPS Arena|Match", meta = (AllowPrivateAccess = "true"))
	int32 TargetScore;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "FPS Arena|Match", meta = (AllowPrivateAccess = "true"))
	int32 TargetTeamKills;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "FPS Arena|Match", meta = (AllowPrivateAccess = "true"))
	int32 TeamKills;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "FPS Arena|Match", meta = (AllowPrivateAccess = "true"))
	int32 WaveNumber;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "FPS Arena|Match", meta = (AllowPrivateAccess = "true"))
	bool bMatchStarted;

	UPROPERTY(ReplicatedUsing = OnRep_MatchEnded, BlueprintReadOnly, Category = "FPS Arena|Match", meta = (AllowPrivateAccess = "true"))
	bool bMatchEnded;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "FPS Arena|Match", meta = (AllowPrivateAccess = "true"))
	FString WinnerName;
};
