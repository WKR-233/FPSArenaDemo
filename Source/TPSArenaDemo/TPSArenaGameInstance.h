#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "TPSArenaGameInstance.generated.h"

UCLASS()
class TPSARENADEMO_API UTPSArenaGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	bool ShouldShowStartupMainMenu() const { return !bGameStartedFromMenu; }
	void MarkGameStartedFromMenu() { bGameStartedFromMenu = true; }

	UFUNCTION(BlueprintCallable, Category = "Arena|Network")
	void HostLanGame(const FString& MapName = TEXT("TestArena"));

	UFUNCTION(BlueprintCallable, Category = "Arena|Network")
	void JoinByIp(const FString& IpAddress);

private:
	bool bGameStartedFromMenu = false;
};
