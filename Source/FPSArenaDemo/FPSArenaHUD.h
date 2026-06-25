#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FPSArenaHUD.generated.h"

UENUM()
enum class EFPSArenaMenuMode : uint8
{
	None,
	Main,
	Pause
};

UCLASS()
class FPSARENADEMO_API AFPSArenaHUD : public AHUD
{
	GENERATED_BODY()

public:
	AFPSArenaHUD();

	virtual void DrawHUD() override;

	UFUNCTION(BlueprintCallable, Category = "FPS Arena|HUD")
	void NotifyHitConfirmed();

	UFUNCTION(BlueprintCallable, Category = "FPS Arena|HUD")
	void NotifyKillConfirmed();

	UFUNCTION(BlueprintCallable, Category = "FPS Arena|HUD")
	void NotifyPlayerDamaged();

	void ShowMainMenu();
	void ShowPauseMenu();
	void HideMenus();
	bool TryGetMenuChoiceAtPosition(const FVector2D& ScreenPosition, int32& OutChoiceIndex) const;
	bool IsPauseButtonAtPosition(const FVector2D& ScreenPosition) const;
	bool IsMenuVisible() const { return MenuMode != EFPSArenaMenuMode::None; }
	bool IsMainMenuVisible() const { return MenuMode == EFPSArenaMenuMode::Main; }
	bool IsPauseMenuVisible() const { return MenuMode == EFPSArenaMenuMode::Pause; }

private:
	struct FMenuButtonHitBox
	{
		FVector2D Position = FVector2D::ZeroVector;
		FVector2D Size = FVector2D::ZeroVector;
		int32 ChoiceIndex = 0;
	};

	void DrawCrosshair(const FVector2D& Center) const;
	void DrawHitMarker(const FVector2D& Center, float Alpha) const;
	void DrawPlayerHealth() const;
	void DrawPauseButton() const;
	void DrawKillMessage(float Alpha) const;
	void DrawWaveInfo() const;
	void DrawEnemyOverlays() const;
	void DrawMatchResult() const;
	void DrawDamageOverlay(float Alpha) const;
	void DrawMenu() const;
	void DrawMenuButton(const FString& Text, int32 ChoiceIndex, const FVector2D& Position, const FVector2D& Size, float Scale, const FLinearColor& Color) const;
	void DrawMenuLine(const FString& Text, const FVector2D& Position, float Scale, const FLinearColor& Color) const;

	UPROPERTY(EditDefaultsOnly, Category = "FPS Arena|HUD")
	TObjectPtr<class USoundBase> KillSound;

	float LastHitConfirmedTime;
	float LastKillConfirmedTime;
	float LastPlayerDamagedTime;
	float HitMarkerDuration;
	float KillMessageDuration;
	float DamageOverlayDuration;
	EFPSArenaMenuMode MenuMode;
	mutable TArray<FMenuButtonHitBox> MenuButtonHitBoxes;
	mutable FMenuButtonHitBox PauseButtonHitBox;
};
