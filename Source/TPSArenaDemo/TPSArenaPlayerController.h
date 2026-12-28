#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TPSArenaPlayerController.generated.h"

UCLASS()
class TPSARENADEMO_API ATPSArenaPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATPSArenaPlayerController();

	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetupInputComponent() override;

	UFUNCTION(Server, Reliable)
	void ServerStartArenaMatch();

	UFUNCTION(Server, Reliable)
	void ServerRestartArenaMatch(int32 ExpectedRound);
	void ActivateMenuChoice(int32 ChoiceIndex);
	void TogglePauseMenu();
	void ToggleCase();
	void HandleReloadOrRotate();

private:
	void SetMenuInput(bool bOpen);
	void ReleasePointer();
	void CapturePointer();
	int32 ObservedRound = 0;
	bool bHandledVictory = false;
	void SyncMenuWithMatchState();
	void ShowStartupMainMenu();
	void ShowMainMenu(bool bPauseGame);
	void HideMenus();
	void HandleNumberKey(int32 Number);
	void HandleEscapePressed();
	void HandleMainMenuPressed();
	void HandleTouchPressed(ETouchIndex::Type FingerIndex, FVector Location);
	void HandleTouchMoved(ETouchIndex::Type FingerIndex, FVector Location);
	void HandleTouchReleased(ETouchIndex::Type FingerIndex, FVector Location);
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
