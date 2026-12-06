#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FPSArenaHUD.generated.h"

class SArenaScreen;
class ULocalPlayer;
class UGameViewportClient;

UENUM()
enum class EFPSArenaMenuMode : uint8 { None, Main, Pause, Victory };

UCLASS()
class FPSARENADEMO_API AFPSArenaHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	UFUNCTION(BlueprintCallable, Category="FPS Arena|HUD")
	void NotifyHitConfirmed();
	UFUNCTION(BlueprintCallable, Category="FPS Arena|HUD")
	void NotifyKillConfirmed();
	UFUNCTION(BlueprintCallable, Category="FPS Arena|HUD")
	void NotifyPlayerDamaged();
	void NotifyFired();
	void ResetFeedback();
	UFUNCTION(BlueprintPure, Category="FPS Arena|HUD")
	FString GetJoinAddress() const;
	UFUNCTION(BlueprintPure, Category="FPS Arena|HUD")
	bool IsEditingAddress() const;
	void ShowMainMenu() { MenuMode = EFPSArenaMenuMode::Main; }
	void ShowPauseMenu() { MenuMode = EFPSArenaMenuMode::Pause; }
	void ShowVictory() { MenuMode = EFPSArenaMenuMode::Victory; }
	void HideMenus() { MenuMode = EFPSArenaMenuMode::None; }
	bool IsMenuVisible() const { return MenuMode != EFPSArenaMenuMode::None; }
	bool IsMainMenuVisible() const { return MenuMode == EFPSArenaMenuMode::Main; }
	bool IsPauseMenuVisible() const { return MenuMode == EFPSArenaMenuMode::Pause; }
	EFPSArenaMenuMode GetMenuMode() const { return MenuMode; }
	#if WITH_EDITOR
	TSharedPtr<SArenaScreen> GetArenaScreen() const { return Screen; }
#endif
	double HitTime = -100., KillTime = -100., DamageTime = -100., FireTime = -100.;

private:
	UPROPERTY(EditDefaultsOnly, Category="FPS Arena|HUD")
	TObjectPtr<class USoundBase> KillSound;
	EFPSArenaMenuMode MenuMode = EFPSArenaMenuMode::None;
	TSharedPtr<SArenaScreen> Screen;
	TSharedPtr<SWidget> PlayerLayer;
	TWeakObjectPtr<ULocalPlayer> LayerOwner;
	TWeakObjectPtr<UGameViewportClient> Viewport;
};
