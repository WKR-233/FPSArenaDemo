#include "TPSArenaGameState.h"
#include "Net/UnrealNetwork.h"

ATPSArenaGameState::ATPSArenaGameState()
{
	TargetScore = 10;
	TargetTeamKills = 25;
	TeamKills = 0;
	WaveNumber = 0;
	bMatchStarted = false;
	bMatchEnded = false;
}

void ATPSArenaGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATPSArenaGameState, TargetScore);
	DOREPLIFETIME(ATPSArenaGameState, TargetTeamKills);
	DOREPLIFETIME(ATPSArenaGameState, TeamKills);
	DOREPLIFETIME(ATPSArenaGameState, WaveNumber);
	DOREPLIFETIME(ATPSArenaGameState, bMatchStarted);
	DOREPLIFETIME(ATPSArenaGameState, bMatchEnded);
	DOREPLIFETIME(ATPSArenaGameState, WinnerName);
	DOREPLIFETIME(ATPSArenaGameState, RoundId);
}

void ATPSArenaGameState::ResetRound()
{
	++RoundId;
	WaveNumber = TeamKills = 0;
	WinnerName.Reset();
	bMatchEnded = false;
	bMatchStarted = true;
	ForceNetUpdate();
}

void ATPSArenaGameState::SetMatchTargets(int32 InTargetScore, int32 InTargetTeamKills)
{
	TargetScore = InTargetScore;
	TargetTeamKills = InTargetTeamKills;
}

void ATPSArenaGameState::SetWaveNumber(int32 InWaveNumber)
{
	WaveNumber = InWaveNumber;
}

void ATPSArenaGameState::SetMatchStarted()
{
	bMatchStarted = true;
}

void ATPSArenaGameState::AddTeamKill()
{
	++TeamKills;
}

void ATPSArenaGameState::EndMatch(const FString& InWinnerName)
{
	if (bMatchEnded)
	{
		return;
	}

	WinnerName = InWinnerName;
	bMatchEnded = true;
	OnRep_MatchEnded();
}

void ATPSArenaGameState::OnRep_MatchEnded()
{
	if (bMatchEnded)
	{
		BP_OnMatchEnded();
	}
}
