#include "TPSArenaGameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

void UTPSArenaGameInstance::HostLanGame(const FString& MapName)
{
	MarkGameStartedFromMenu();

	if (UWorld* World = GetWorld())
	{
		UGameplayStatics::OpenLevel(World, FName(*MapName), true, TEXT("listen"));
	}
}

void UTPSArenaGameInstance::JoinByIp(const FString& IpAddress)
{
	MarkGameStartedFromMenu();

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
		{
			PlayerController->ClientTravel(IpAddress, TRAVEL_Absolute);
		}
	}
}
