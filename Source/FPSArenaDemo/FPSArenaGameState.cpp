#include "FPSArenaGameState.h"
#include "Net/UnrealNetwork.h"

AFPSArenaGameState::AFPSArenaGameState()
{
	TargetScore = 10;
	TargetTeamKills = 25;
	TeamKills = 0;
	WaveNumber = 0;
	bMatchStarted = false;
	bMatchEnded = false;
}

void AFPSArenaGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFPSArenaGameState, TargetScore);
	DOREPLIFETIME(AFPSArenaGameState, TargetTeamKills);
	DOREPLIFETIME(AFPSArenaGameState, TeamKills);
	DOREPLIFETIME(AFPSArenaGameState, WaveNumber);
	DOREPLIFETIME(AFPSArenaGameState, bMatchStarted);
	DOREPLIFETIME(AFPSArenaGameState, bMatchEnded);
	DOREPLIFETIME(AFPSArenaGameState, WinnerName);
	DOREPLIFETIME(AFPSArenaGameState, RoundId);
}

void AFPSArenaGameState::ResetRound()
{
	++RoundId;
	WaveNumber = TeamKills = 0;
	WinnerName.Reset();
	bMatchEnded = false;
	bMatchStarted = true;
	ForceNetUpdate();
}

void AFPSArenaGameState::SetMatchTargets(int32 InTargetScore, int32 InTargetTeamKills)
{
	TargetScore = InTargetScore;
	TargetTeamKills = InTargetTeamKills;
}

void AFPSArenaGameState::SetWaveNumber(int32 InWaveNumber)
{
	WaveNumber = InWaveNumber;
}

void AFPSArenaGameState::SetMatchStarted()
{
	bMatchStarted = true;
}

void AFPSArenaGameState::AddTeamKill()
{
	++TeamKills;
}

void AFPSArenaGameState::EndMatch(const FString& InWinnerName)
{
	if (bMatchEnded)
	{
		return;
	}

	WinnerName = InWinnerName;
	bMatchEnded = true;
	OnRep_MatchEnded();
}

void AFPSArenaGameState::OnRep_MatchEnded()
{
	if (bMatchEnded)
	{
		BP_OnMatchEnded();
	}
}
