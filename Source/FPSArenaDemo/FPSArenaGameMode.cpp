#include "FPSArenaGameMode.h"
#include "ArenaNavigation.h"
#include "EngineUtils.h"
#include "EnemyCharacter.h"
#include "EnemySquadManager.h"
#include "FPSArenaCharacter.h"
#include "FPSArenaGameInstance.h"
#include "FPSArenaGameState.h"
#include "FPSArenaHUD.h"
#include "FPSArenaPlayerController.h"
#include "FPSArenaPlayerState.h"
#include "RuntimeArenaFloor.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

AFPSArenaGameMode::AFPSArenaGameMode()
{
	DefaultPawnClass = AFPSArenaCharacter::StaticClass();
	GameStateClass = AFPSArenaGameState::StaticClass();
	PlayerStateClass = AFPSArenaPlayerState::StaticClass();
	HUDClass = AFPSArenaHUD::StaticClass();
	PlayerControllerClass = AFPSArenaPlayerController::StaticClass();

	TargetScore = 10;
	TargetTeamKills = 25;
	RespawnDelay = 3.0f;
	InitialEnemyCount = 3;
	MaxAliveEnemies = 6;
	EnemySpawnDelay = 4.0f;
	MinEnemySpawnDistanceFromPlayers = 1200.0f;
	EnemyClass = AEnemyCharacter::StaticClass();
	CurrentWaveNumber = 0;
}

void AFPSArenaGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (AFPSArenaGameState* ArenaGameState = GetGameState<AFPSArenaGameState>())
	{
		ArenaGameState->SetMatchTargets(TargetScore, TargetTeamKills);
	}

	BuildRuntimeArena();
	SquadManager = GetWorld()->SpawnActor<AEnemySquadManager>();

	if (UFPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UFPSArenaGameInstance>())
	{
		if (ArenaGameInstance->ShouldShowStartupMainMenu())
		{
			return;
		}
	}

	StartArenaMatch();
}

void AFPSArenaGameMode::StartArenaMatch()
{
	if (CurrentWaveNumber > 0 || GetWorldTimerManager().IsTimerActive(WaveTimer))
	{
		return;
	}

	if (AFPSArenaGameState* ArenaGameState = GetGameState<AFPSArenaGameState>())
	{
		ArenaGameState->SetMatchStarted();
	}

	GetWorldTimerManager().SetTimer(WaveTimer, this, &AFPSArenaGameMode::SpawnInitialEnemies, 0.8f, false);
}

void AFPSArenaGameMode::RestartArenaMatch(int32 ExpectedRound)
{
	auto* State = GetGameState<AFPSArenaGameState>();
	if (!State || !State->IsMatchEnded() || State->GetRoundId() != ExpectedRound)
	{
		return;
	}

	// All outstanding callbacks owned by this mode are spawn/wave timers.
	GetWorldTimerManager().ClearAllTimersForObject(this);
	for (TActorIterator<AEnemyCharacter> Enemy(GetWorld()); Enemy; ++Enemy)
	{
		Enemy->Destroy();
	}
	for (TActorIterator<AFPSArenaCharacter> Pawn(GetWorld()); Pawn; ++Pawn)
	{
		Pawn->Destroy();
	}
	for (APlayerState* Player : State->PlayerArray)
	{
		if (auto* ArenaPlayer = Cast<AFPSArenaPlayerState>(Player))
		{
			ArenaPlayer->ResetArenaStats();
		}
	}
	State->ResetRound();
	CurrentWaveNumber = 0;
	for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		RestartPlayer(It->Get());
	}
	StartNextWave();
}

void AFPSArenaGameMode::HandleEnemyKilled(AEnemyCharacter* Enemy, AController* KillerController)
{
	if (AFPSArenaGameState* ArenaGameState = GetGameState<AFPSArenaGameState>())
	{
		if (ArenaGameState->IsMatchEnded())
		{
			return;
		}

		ArenaGameState->AddTeamKill();
	}

	if (KillerController)
	{
		if (AFPSArenaPlayerState* KillerState = KillerController->GetPlayerState<AFPSArenaPlayerState>())
		{
			KillerState->AddKill(Enemy ? Enemy->GetScoreValue() : 1);
		}

		if (AFPSArenaCharacter* KillerCharacter = Cast<AFPSArenaCharacter>(KillerController->GetPawn()))
		{
			KillerCharacter->ClientKillConfirmed();
		}
	}

	CheckVictory(KillerController);

	if (const AFPSArenaGameState* ArenaGameState = GetGameState<AFPSArenaGameState>(); ArenaGameState && ArenaGameState->IsMatchEnded())
	{
		return;
	}

	if (CountAliveEnemies(Enemy) <= 0)
	{
		GetWorldTimerManager().SetTimer(WaveTimer, this, &AFPSArenaGameMode::StartNextWave, EnemySpawnDelay, false);
	}
}

void AFPSArenaGameMode::HandlePlayerKilled(AController* VictimController, AController* KillerController)
{
	if (AFPSArenaPlayerState* VictimState = VictimController ? VictimController->GetPlayerState<AFPSArenaPlayerState>() : nullptr)
	{
		VictimState->AddDeath();
	}

	FTimerHandle RespawnTimerHandle;
	FTimerDelegate RespawnDelegate;
	RespawnDelegate.BindUObject(this, &AFPSArenaGameMode::RespawnController, VictimController);
	GetWorldTimerManager().SetTimer(RespawnTimerHandle, RespawnDelegate, RespawnDelay, false);
}

void AFPSArenaGameMode::SpawnInitialEnemies()
{
	StartNextWave();
}

void AFPSArenaGameMode::StartNextWave()
{
	AFPSArenaGameState* ArenaGameState = GetGameState<AFPSArenaGameState>();
	if (ArenaGameState && ArenaGameState->IsMatchEnded())
	{
		return;
	}

	++CurrentWaveNumber;
	if (ArenaGameState)
	{
		ArenaGameState->SetWaveNumber(CurrentWaveNumber);
	}

	const int32 WaveEnemyCount = FMath::Clamp(InitialEnemyCount + CurrentWaveNumber - 1, 1, MaxAliveEnemies);
	for (int32 Index = 0; Index < WaveEnemyCount; ++Index)
	{
		SpawnEnemy();
	}

	UE_LOG(LogTemp, Log, TEXT("FPSArenaGameMode: Started wave %d with %d enemies."), CurrentWaveNumber, WaveEnemyCount);
}

void AFPSArenaGameMode::SpawnEnemy()
{
	if (!EnemyClass)
	{
		return;
	}

	TArray<AActor*> AliveEnemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemyCharacter::StaticClass(), AliveEnemies);
	if (AliveEnemies.Num() >= MaxAliveEnemies)
	{
		return;
	}

	FRotator SpawnRotation = FRotator::ZeroRotator;
	FVector SpawnLocation = FVector::ZeroVector;
	if (!ResolveEnemySpawnTransform(SpawnLocation, SpawnRotation))
	{
		UE_LOG(LogTemp, Warning, TEXT("FPSArenaGameMode: Could not find a navigable enemy spawn location. Check NavMeshBoundsVolume and press P/Rebuild Navigation in the editor."));
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AEnemyCharacter* SpawnedEnemy = GetWorld()->SpawnActor<AEnemyCharacter>(EnemyClass, SpawnLocation, SpawnRotation, SpawnParams);
	if (SpawnedEnemy)
	{
		SpawnedEnemy->SpawnDefaultController();
		UE_LOG(LogTemp, Log, TEXT("FPSArenaGameMode: Spawned enemy at %s."), *SpawnLocation.ToCompactString());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("FPSArenaGameMode: SpawnActor failed for EnemyClass %s."), *GetNameSafe(EnemyClass.Get()));
	}
}

void AFPSArenaGameMode::BuildRuntimeArena()
{
	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> Floors;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("ArenaFloor"), Floors);
	AActor* ExistingBounds = UGameplayStatics::GetActorOfClass(GetWorld(), ANavMeshBoundsVolume::StaticClass());
	if (Floors.IsEmpty() && !ExistingBounds)
	{
		GetWorld()->SpawnActor<ARuntimeArenaFloor>(FVector(0, 0, -30), FRotator::ZeroRotator);
	}
	if (ExistingBounds)
	{
		// PIE initializes the navigation system after the game mode begins play.
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ArenaNavigation::RefreshAuthoredGeometry(GetWorld());
		}));
		return;
	}

	ANavMeshBoundsVolume* NavVolume = GetWorld()->SpawnActor<ANavMeshBoundsVolume>(ANavMeshBoundsVolume::StaticClass(), FVector(0.0f, 0.0f, 220.0f), FRotator::ZeroRotator);
	if (NavVolume)
	{
		// A volume spawned at runtime has no editor brush. Supply real bounds to Recast.
		UBoxComponent* Bounds = NewObject<UBoxComponent>(NavVolume);
		Bounds->SetupAttachment(NavVolume->GetRootComponent());
		Bounds->SetBoxExtent(FVector(3000, 3000, 500));
		Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bounds->SetCanEverAffectNavigation(false);
		Bounds->RegisterComponent();
	}

	if (UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		if (NavVolume)
		{
			NavSystem->OnNavigationBoundsUpdated(NavVolume);
		}
		NavSystem->Build();
	}
}

int32 AFPSArenaGameMode::CountAliveEnemies(AEnemyCharacter* ExcludedEnemy) const
{
	TArray<AActor*> EnemyActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemyCharacter::StaticClass(), EnemyActors);

	int32 AliveCount = 0;
	for (AActor* EnemyActor : EnemyActors)
	{
		AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(EnemyActor);
		if (Enemy && Enemy != ExcludedEnemy && Enemy->IsAlive())
		{
			++AliveCount;
		}
	}

	return AliveCount;
}

void AFPSArenaGameMode::RespawnController(AController* Controller)
{
	if (IsValid(Controller) && !Controller->GetPawn())
	{
		RestartPlayer(Controller);
	}
}

void AFPSArenaGameMode::CheckVictory(AController* PotentialWinner)
{
	AFPSArenaGameState* ArenaGameState = GetGameState<AFPSArenaGameState>();
	if (!ArenaGameState || ArenaGameState->IsMatchEnded())
	{
		return;
	}

	FString WinnerName = TEXT("Team");
	if (ArenaGameState->GetTeamKills() >= TargetTeamKills)
	{
		ArenaGameState->EndMatch(WinnerName);
		StopAllEnemiesForMatchEnd();
	}
}

void AFPSArenaGameMode::StopAllEnemiesForMatchEnd()
{
	TArray<AActor*> EnemyActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemyCharacter::StaticClass(), EnemyActors);
	for (AActor* EnemyActor : EnemyActors)
	{
		if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(EnemyActor))
		{
			Enemy->DisableForMatchEnd();
		}
	}
}

bool AFPSArenaGameMode::ResolveEnemySpawnTransform(FVector& OutLocation, FRotator& OutRotation) const
{
	TArray<AActor*> EnemySpawns;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("EnemySpawn"), EnemySpawns);

	for (int32 Attempt = 0; Attempt < EnemySpawns.Num(); ++Attempt)
	{
		const AActor* SpawnActor = EnemySpawns[FMath::RandRange(0, EnemySpawns.Num() - 1)];
		if (!SpawnActor)
		{
			continue;
		}

		if (ProjectPointToNavigation(SpawnActor->GetActorLocation(), OutLocation) && IsEnemySpawnLocationSafe(OutLocation))
		{
			OutRotation = SpawnActor->GetActorRotation();
			return true;
		}
	}

	TArray<AActor*> PlayerStarts;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), PlayerStarts);
	for (AActor* PlayerStart : PlayerStarts)
	{
		if (!PlayerStart)
		{
			continue;
		}

		const FVector CandidateLocation = PlayerStart->GetActorLocation() + FVector(FMath::RandRange(-2200.0f, 2200.0f), FMath::RandRange(1000.0f, 2400.0f), 0.0f);
		if (ProjectPointToNavigation(CandidateLocation, OutLocation) && IsEnemySpawnLocationSafe(OutLocation))
		{
			OutRotation = PlayerStart->GetActorRotation();
			return true;
		}
	}

	for (int32 Attempt = 0; Attempt < 32; ++Attempt)
	{
		const FVector CandidateLocation(FMath::RandRange(-2600.0f, 2600.0f), FMath::RandRange(-2600.0f, 2600.0f), 120.0f);
		if (ProjectPointToNavigation(CandidateLocation, OutLocation) && IsEnemySpawnLocationSafe(OutLocation))
		{
			OutRotation = FRotator::ZeroRotator;
			return true;
		}
	}

	return false;
}

bool AFPSArenaGameMode::ProjectPointToNavigation(const FVector& DesiredLocation, FVector& OutLocation) const
{
	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("FPSArenaGameMode: NavigationSystemV1 is not available."));
		return false;
	}

	FNavLocation ProjectedLocation;
	const FVector QueryExtent(1000.0f, 1000.0f, 600.0f);
	if (NavSystem->ProjectPointToNavigation(DesiredLocation, ProjectedLocation, QueryExtent))
	{
		OutLocation = ProjectedLocation.Location + FVector(0.0f, 0.0f, 88.0f);
		return true;
	}

	UE_LOG(LogTemp, Verbose, TEXT("FPSArenaGameMode: Location %s is not on NavMesh."), *DesiredLocation.ToCompactString());
	return false;
}

bool AFPSArenaGameMode::IsEnemySpawnLocationSafe(const FVector& Location) const
{
	const float MinDistanceSq = FMath::Square(MinEnemySpawnDistanceFromPlayers);

	TArray<AActor*> PlayerActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AFPSArenaCharacter::StaticClass(), PlayerActors);
	for (const AActor* PlayerActor : PlayerActors)
	{
		if (PlayerActor && FVector::DistSquared2D(Location, PlayerActor->GetActorLocation()) < MinDistanceSq)
		{
			return false;
		}
	}

	TArray<AActor*> PlayerStarts;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), PlayerStarts);
	for (const AActor* PlayerStart : PlayerStarts)
	{
		if (PlayerStart && FVector::DistSquared2D(Location, PlayerStart->GetActorLocation()) < MinDistanceSq)
		{
			return false;
		}
	}

	return true;
}
