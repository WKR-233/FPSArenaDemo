#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "TPSArenaHUD.generated.h"

class SArenaScreen;
class ULocalPlayer;
class UGameViewportClient;

UENUM()
enum class ETPSArenaMenuMode : uint8 { None, Main, Pause, Victory, Case };

UCLASS()
class TPSARENADEMO_API ATPSArenaHUD : public AHUD
{
	GENERATED_BODY()
public:
	ATPSArenaHUD();
	UPROPERTY() TArray<TObjectPtr<class UTexture2D>> CaseIcons;
	virtual void DrawHUD() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	UFUNCTION(BlueprintCallable, Category="Arena|HUD")
	void NotifyHitConfirmed();
	UFUNCTION(BlueprintCallable, Category="Arena|HUD")
	void NotifyKillConfirmed();
	UFUNCTION(BlueprintCallable, Category="Arena|HUD")
	void NotifyPlayerDamaged();
	void NotifyFired();
	void ResetFeedback();
	UFUNCTION(BlueprintPure, Category="Arena|HUD")
	FString GetJoinAddress() const;
	UFUNCTION(BlueprintPure, Category="Arena|HUD")
	bool IsEditingAddress() const;
	void ShowMainMenu() { MenuMode = ETPSArenaMenuMode::Main; }
	void ShowPauseMenu() { MenuMode = ETPSArenaMenuMode::Pause; }
	void ShowCase() { MenuMode = ETPSArenaMenuMode::Case; }
	void ShowVictory() { MenuMode = ETPSArenaMenuMode::Victory; }
	void HideMenus() { MenuMode = ETPSArenaMenuMode::None; }
	bool IsMenuVisible() const { return MenuMode != ETPSArenaMenuMode::None; }
	bool IsMainMenuVisible() const { return MenuMode == ETPSArenaMenuMode::Main; }
	bool IsPauseMenuVisible() const { return MenuMode == ETPSArenaMenuMode::Pause; }
	ETPSArenaMenuMode GetMenuMode() const { return MenuMode; }
	TSharedPtr<SArenaScreen> GetArenaScreen() const { return Screen; }
	double HitTime = -100., KillTime = -100., DamageTime = -100., FireTime = -100.;

private:
	UPROPERTY(EditDefaultsOnly, Category="Arena|HUD")
	TObjectPtr<class USoundBase> KillSound;
	ETPSArenaMenuMode MenuMode = ETPSArenaMenuMode::None;
	TSharedPtr<SArenaScreen> Screen;
	TSharedPtr<SWidget> PlayerLayer;
	TWeakObjectPtr<ULocalPlayer> LayerOwner;
	TWeakObjectPtr<UGameViewportClient> Viewport;
};
