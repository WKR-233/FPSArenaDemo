#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FPSArenaGameMode.generated.h"

class AEnemyCharacter;
class AEnemySquadManager;

UCLASS(Config = Game)
class FPSARENADEMO_API AFPSArenaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFPSArenaGameMode();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "FPS Arena|Match")
	void StartArenaMatch();
	void RestartArenaMatch(int32 ExpectedRound);

	void HandleEnemyKilled(AEnemyCharacter* Enemy, AController* KillerController);
	void HandlePlayerKilled(AController* VictimController, AController* KillerController);

protected:
	void SpawnInitialEnemies();
	void StartNextWave();
	void SpawnEnemy();
	void RespawnController(AController* Controller);
	void CheckVictory(AController* PotentialWinner);
	void BuildRuntimeArena();
	void StopAllEnemiesForMatchEnd();
	int32 CountAliveEnemies(AEnemyCharacter* ExcludedEnemy = nullptr) const;
	bool ResolveEnemySpawnTransform(FVector& OutLocation, FRotator& OutRotation) const;
	bool ProjectPointToNavigation(const FVector& DesiredLocation, FVector& OutLocation) const;
	bool IsEnemySpawnLocationSafe(const FVector& Location) const;

private:
	UPROPERTY(EditDefaultsOnly, Config, Category = "FPS Arena|Rules")
	int32 TargetScore;

	UPROPERTY(EditDefaultsOnly, Config, Category = "FPS Arena|Rules")
	int32 TargetTeamKills;

	UPROPERTY(EditDefaultsOnly, Config, Category = "FPS Arena|Rules")
	float RespawnDelay;

	UPROPERTY(EditDefaultsOnly, Config, Category = "FPS Arena|Enemies")
	int32 InitialEnemyCount;

	UPROPERTY(EditDefaultsOnly, Config, Category = "FPS Arena|Enemies")
	int32 MaxAliveEnemies;

	UPROPERTY(EditDefaultsOnly, Config, Category = "FPS Arena|Enemies")
	float EnemySpawnDelay;

	UPROPERTY(EditDefaultsOnly, Config, Category = "FPS Arena|Enemies")
	float MinEnemySpawnDistanceFromPlayers;

	UPROPERTY(EditDefaultsOnly, Category = "FPS Arena|Enemies")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	UPROPERTY()
	TObjectPtr<AEnemySquadManager> SquadManager;

	FTimerHandle WaveTimer;
	int32 CurrentWaveNumber;
};
