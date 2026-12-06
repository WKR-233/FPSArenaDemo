#include "FPSArenaPlayerState.h"
#include "Net/UnrealNetwork.h"

AFPSArenaPlayerState::AFPSArenaPlayerState()
{
	KillCount = 0;
	DeathCount = 0;
	SetScore(0.0f);
}

void AFPSArenaPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFPSArenaPlayerState, KillCount);
	DOREPLIFETIME(AFPSArenaPlayerState, DeathCount);
}

void AFPSArenaPlayerState::AddKill(int32 ScoreAward)
{
	++KillCount;
	SetScore(GetScore() + ScoreAward);
}

void AFPSArenaPlayerState::ResetArenaStats()
{
	KillCount = DeathCount = 0;
	SetScore(0.f);
	ForceNetUpdate();
}

void AFPSArenaPlayerState::AddDeath()
{
	++DeathCount;
}
