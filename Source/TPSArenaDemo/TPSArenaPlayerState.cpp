#include "TPSArenaPlayerState.h"
#include "Net/UnrealNetwork.h"

ATPSArenaPlayerState::ATPSArenaPlayerState()
{
	KillCount = 0;
	DeathCount = 0;
	SetScore(0.0f);
}

void ATPSArenaPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ATPSArenaPlayerState, KillCount);
	DOREPLIFETIME(ATPSArenaPlayerState, DeathCount);
}

void ATPSArenaPlayerState::AddKill(int32 ScoreAward)
{
	++KillCount;
	SetScore(GetScore() + ScoreAward);
}

void ATPSArenaPlayerState::ResetArenaStats()
{
	KillCount = DeathCount = 0;
	SetScore(0.f);
	ForceNetUpdate();
}

void ATPSArenaPlayerState::AddDeath()
{
	++DeathCount;
}
