#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "FPSArenaGameInstance.generated.h"

UCLASS()
class FPSARENADEMO_API UFPSArenaGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	bool ShouldShowStartupMainMenu() const { return !bGameStartedFromMenu; }
	void MarkGameStartedFromMenu() { bGameStartedFromMenu = true; }
	void ResetStartupMainMenu() { bGameStartedFromMenu = false; }

	UFUNCTION(BlueprintCallable, Category = "FPS Arena|Network")
	void HostLanGame(const FString& MapName = TEXT("TestArena"));

	UFUNCTION(BlueprintCallable, Category = "FPS Arena|Network")
	void JoinByIp(const FString& IpAddress);

	UFUNCTION(BlueprintCallable, Category = "FPS Arena|Network")
	void ReturnToMainMenu();

private:
	bool bGameStartedFromMenu = false;
};
