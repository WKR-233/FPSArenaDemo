#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "FPSArenaPlayerController.generated.h"

UCLASS()
class FPSARENADEMO_API AFPSArenaPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AFPSArenaPlayerController();

	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetupInputComponent() override;

	UFUNCTION(Server, Reliable)
	void ServerStartArenaMatch();

private:
	void SyncMenuWithMatchState();
	void ShowStartupMainMenu();
	void TogglePauseMenu();
	void ShowMainMenu(bool bPauseGame);
	void HideMenus();
	void HandleMenuChoice(int32 ChoiceIndex);
	void HandleEscapePressed();
	void HandleMainMenuPressed();
	void HandleMenuChoiceOne();
	void HandleMenuChoiceTwo();
	void HandleMenuChoiceThree();
	void HandleMenuChoiceFour();
	void HandlePointerPressed();
	void HandleTouchPressed(ETouchIndex::Type FingerIndex, FVector Location);
	void HandleTouchMoved(ETouchIndex::Type FingerIndex, FVector Location);
	void HandleTouchReleased(ETouchIndex::Type FingerIndex, FVector Location);
	bool GetPointerScreenPosition(FVector2D& OutScreenPosition);
	void UpdateMobileTouchControls(float DeltaTime);
	void ClearMobileTouch(ETouchIndex::Type FingerIndex);

	bool bHandledReplicatedMatchStart;
	bool bMobileMoveTouchActive;
	bool bMobileLookTouchActive;
	ETouchIndex::Type MobileMoveFingerIndex;
	ETouchIndex::Type MobileLookFingerIndex;
	FVector2D MobileMoveStartPosition;
	FVector2D MobileMoveCurrentPosition;
	FVector2D MobileLookLastPosition;
	float MobileMoveRadius;
	float MobileLookSensitivity;
};
