#include "TPSArenaGameMode.h"
#include "ArenaNavigation.h"
#include "EngineUtils.h"
#include "EnemyCharacter.h"
#include "EnemySquadManager.h"
#include "TPSArenaCharacter.h"
#include "TPSArenaGameInstance.h"
#include "TPSArenaGameState.h"
#include "TPSArenaHUD.h"
#include "TPSArenaPlayerController.h"
#include "TPSArenaPlayerState.h"
#include "RuntimeArenaFloor.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

ATPSArenaGameMode::ATPSArenaGameMode()
{
	DefaultPawnClass = ATPSArenaCharacter::StaticClass();
	GameStateClass = ATPSArenaGameState::StaticClass();
	PlayerStateClass = ATPSArenaPlayerState::StaticClass();
	HUDClass = ATPSArenaHUD::StaticClass();
	PlayerControllerClass = ATPSArenaPlayerController::StaticClass();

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

void ATPSArenaGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (ATPSArenaGameState* ArenaGameState = GetGameState<ATPSArenaGameState>())
	{
		ArenaGameState->SetMatchTargets(TargetScore, TargetTeamKills);
	}

	BuildRuntimeArena();
	if (GetNetMode() == NM_Standalone && UGameplayStatics::HasOption(OptionsString, TEXT("ParkourTest")))
	{
		auto* State = GetGameState<ATPSArenaGameState>();
		State->bParkourTest = true;
		State->SetMatchStarted();
		return;
	}
	SquadManager = GetWorld()->SpawnActor<AEnemySquadManager>();

	if (UTPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UTPSArenaGameInstance>())
	{
		if (ArenaGameInstance->ShouldShowStartupMainMenu())
		{
			return;
		}
	}

	StartArenaMatch();
}

void ATPSArenaGameMode::StartArenaMatch()
{
	if (const auto* State = GetGameState<ATPSArenaGameState>(); State && State->bParkourTest) return;
	if (CurrentWaveNumber > 0 || GetWorldTimerManager().IsTimerActive(WaveTimer))
	{
		return;
	}

	if (ATPSArenaGameState* ArenaGameState = GetGameState<ATPSArenaGameState>())
	{
		ArenaGameState->SetMatchStarted();
	}

	GetWorldTimerManager().SetTimer(WaveTimer, this, &ATPSArenaGameMode::StartNextWave, 0.8f, false);
}

void ATPSArenaGameMode::RestartArenaMatch(int32 ExpectedRound)
{
	auto* State = GetGameState<ATPSArenaGameState>();
	if (!State || !State->IsMatchEnded() || State->GetRoundId() != ExpectedRound)
	{
		return;
	}

	// 重开前清掉上一局的刷怪和波次计时器。
	GetWorldTimerManager().ClearAllTimersForObject(this);
	for (TActorIterator<AArenaLoot> Drop(GetWorld()); Drop; ++Drop) Drop->Destroy();
	for (TActorIterator<AEnemyCharacter> Enemy(GetWorld()); Enemy; ++Enemy)
	{
		Enemy->Destroy();
	}
	for (TActorIterator<ATPSArenaCharacter> Pawn(GetWorld()); Pawn; ++Pawn)
	{
		Pawn->Destroy();
	}
	for (APlayerState* Player : State->PlayerArray)
	{
		if (auto* ArenaPlayer = Cast<ATPSArenaPlayerState>(Player))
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

void ATPSArenaGameMode::HandleEnemyKilled(AEnemyCharacter* Enemy, AController* KillerController)
{
	if (ATPSArenaGameState* ArenaGameState = GetGameState<ATPSArenaGameState>())
	{
		if (ArenaGameState->IsMatchEnded())
		{
			return;
		}

		ArenaGameState->AddTeamKill();
	}

	if (Enemy && FMath::FRand() < .9f)
	{
		const FVector Location = Enemy->GetNavAgentLocation() + FVector(0,0,12);
		GetWorld()->SpawnActor<AArenaLoot>(Location, FRotator::ZeroRotator);
	}

	if (KillerController)
	{
		if (ATPSArenaPlayerState* KillerState = KillerController->GetPlayerState<ATPSArenaPlayerState>())
		{
			KillerState->AddKill(Enemy ? Enemy->GetScoreValue() : 1);
		}

		if (ATPSArenaCharacter* KillerCharacter = Cast<ATPSArenaCharacter>(KillerController->GetPawn()))
		{
			KillerCharacter->ClientKillConfirmed();
		}
	}

	CheckVictory();

	if (const ATPSArenaGameState* ArenaGameState = GetGameState<ATPSArenaGameState>(); ArenaGameState && ArenaGameState->IsMatchEnded())
	{
		return;
	}

	if (!HasLivingEnemy(Enemy))
	{
		GetWorldTimerManager().SetTimer(WaveTimer, this, &ATPSArenaGameMode::StartNextWave, EnemySpawnDelay, false);
	}
}

void ATPSArenaGameMode::HandlePlayerKilled(AController* VictimController, AController* KillerController)
{
	if (ATPSArenaPlayerState* VictimState = VictimController ? VictimController->GetPlayerState<ATPSArenaPlayerState>() : nullptr)
	{
		VictimState->AddDeath();
	}

	FTimerHandle RespawnTimerHandle;
	FTimerDelegate RespawnDelegate;
	RespawnDelegate.BindUObject(this, &ATPSArenaGameMode::RespawnController, VictimController);
	GetWorldTimerManager().SetTimer(RespawnTimerHandle, RespawnDelegate, RespawnDelay, false);
}

void ATPSArenaGameMode::StartNextWave()
{
	ATPSArenaGameState* ArenaGameState = GetGameState<ATPSArenaGameState>();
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

	UE_LOG(LogTemp, Log, TEXT("TPSArenaGameMode: Started wave %d with %d enemies."), CurrentWaveNumber, WaveEnemyCount);
}

void ATPSArenaGameMode::SpawnEnemy()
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
		UE_LOG(LogTemp, Warning, TEXT("TPSArenaGameMode: Could not find a navigable enemy spawn location. Check NavMeshBoundsVolume and press P/Rebuild Navigation in the editor."));
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AEnemyCharacter* SpawnedEnemy = GetWorld()->SpawnActor<AEnemyCharacter>(EnemyClass, SpawnLocation, SpawnRotation, SpawnParams);
	if (SpawnedEnemy)
	{
		SpawnedEnemy->SpawnDefaultController();
		UE_LOG(LogTemp, Log, TEXT("TPSArenaGameMode: Spawned enemy at %s."), *SpawnLocation.ToCompactString());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("TPSArenaGameMode: SpawnActor failed for EnemyClass %s."), *GetNameSafe(EnemyClass.Get()));
	}
}

void ATPSArenaGameMode::BuildRuntimeArena()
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
		// PIE 下，导航系统在 GameMode 的 BeginPlay 之后才初始化。
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ArenaNavigation::RefreshAuthoredGeometry(GetWorld());
		}));
		return;
	}

	ANavMeshBoundsVolume* NavVolume = GetWorld()->SpawnActor<ANavMeshBoundsVolume>(ANavMeshBoundsVolume::StaticClass(), FVector(0.0f, 0.0f, 220.0f), FRotator::ZeroRotator);
	if (NavVolume)
	{
		// 运行时生成的导航体积没有编辑器笔刷，需要给 Recast 指定实际边界。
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

bool ATPSArenaGameMode::HasLivingEnemy(AEnemyCharacter* ExcludedEnemy) const
{
	for (TActorIterator<AEnemyCharacter> It(GetWorld()); It; ++It)
		if (*It != ExcludedEnemy && It->IsAlive()) return true;
	return false;
}

void ATPSArenaGameMode::RespawnController(AController* Controller)
{
	if (IsValid(Controller) && !Controller->GetPawn())
	{
		RestartPlayer(Controller);
	}
}

void ATPSArenaGameMode::CheckVictory()
{
	ATPSArenaGameState* ArenaGameState = GetGameState<ATPSArenaGameState>();
	if (!ArenaGameState || ArenaGameState->IsMatchEnded())
	{
		return;
	}

	if (ArenaGameState->GetTeamKills() >= TargetTeamKills)
	{
		ArenaGameState->EndMatch(TEXT("Team"));
		StopAllEnemiesForMatchEnd();
	}
}

void ATPSArenaGameMode::StopAllEnemiesForMatchEnd()
{
	for (TActorIterator<AEnemyCharacter> It(GetWorld()); It; ++It)
		It->DisableForMatchEnd();
}

bool ATPSArenaGameMode::ResolveEnemySpawnTransform(FVector& OutLocation, FRotator& OutRotation) const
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

bool ATPSArenaGameMode::ProjectPointToNavigation(const FVector& DesiredLocation, FVector& OutLocation) const
{
	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("TPSArenaGameMode: NavigationSystemV1 is not available."));
		return false;
	}

	FNavLocation ProjectedLocation;
	const FVector QueryExtent(1000.0f, 1000.0f, 600.0f);
	if (NavSystem->ProjectPointToNavigation(DesiredLocation, ProjectedLocation, QueryExtent))
	{
		OutLocation = ProjectedLocation.Location + FVector(0.0f, 0.0f, 88.0f);
		return true;
	}

	UE_LOG(LogTemp, Verbose, TEXT("TPSArenaGameMode: Location %s is not on NavMesh."), *DesiredLocation.ToCompactString());
	return false;
}

bool ATPSArenaGameMode::IsEnemySpawnLocationSafe(const FVector& Location) const
{
	const float MinDistanceSq = FMath::Square(MinEnemySpawnDistanceFromPlayers);

	TArray<AActor*> PlayerActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATPSArenaCharacter::StaticClass(), PlayerActors);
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
