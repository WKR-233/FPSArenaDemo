#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TPSArenaGameMode.generated.h"

class AEnemyCharacter;
class AEnemySquadManager;

UCLASS(Config = Game)
class TPSARENADEMO_API ATPSArenaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATPSArenaGameMode();
	AEnemySquadManager* GetSquadManager() const { return SquadManager.Get(); }

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Arena|Match")
	void StartArenaMatch();
	void RestartArenaMatch(int32 ExpectedRound);

	void HandleEnemyKilled(AEnemyCharacter* Enemy, AController* KillerController);
	void HandlePlayerKilled(AController* VictimController, AController* KillerController);

protected:
	void StartNextWave();
	void SpawnEnemy();
	void RespawnController(AController* Controller);
	void CheckVictory();
	void BuildRuntimeArena();
	void StopAllEnemiesForMatchEnd();
	bool HasLivingEnemy(AEnemyCharacter* ExcludedEnemy) const;
	bool ResolveEnemySpawnTransform(FVector& OutLocation, FRotator& OutRotation) const;
	bool ProjectPointToNavigation(const FVector& DesiredLocation, FVector& OutLocation) const;
	bool IsEnemySpawnLocationSafe(const FVector& Location) const;

private:
	UPROPERTY(EditDefaultsOnly, Config, Category = "Arena|Rules")
	int32 TargetScore;

	UPROPERTY(EditDefaultsOnly, Config, Category = "Arena|Rules")
	int32 TargetTeamKills;

	UPROPERTY(EditDefaultsOnly, Config, Category = "Arena|Rules")
	float RespawnDelay;

	UPROPERTY(EditDefaultsOnly, Config, Category = "Arena|Enemies")
	int32 InitialEnemyCount;

	UPROPERTY(EditDefaultsOnly, Config, Category = "Arena|Enemies")
	int32 MaxAliveEnemies;

	UPROPERTY(EditDefaultsOnly, Config, Category = "Arena|Enemies")
	float EnemySpawnDelay;

	UPROPERTY(EditDefaultsOnly, Config, Category = "Arena|Enemies")
	float MinEnemySpawnDistanceFromPlayers;

	UPROPERTY(EditDefaultsOnly, Category = "Arena|Enemies")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	UPROPERTY()
	TObjectPtr<AEnemySquadManager> SquadManager;

	FTimerHandle WaveTimer;
	int32 CurrentWaveNumber;
};
