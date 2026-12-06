#include "FPSArenaPlayerController.h"
#include "FPSArenaGameInstance.h"
#include "FPSArenaCharacter.h"
#include "FPSArenaGameMode.h"
#include "FPSArenaGameState.h"
#include "FPSArenaHUD.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AFPSArenaPlayerController::AFPSArenaPlayerController()
{
	bHandledReplicatedMatchStart = false;
	bMobileMoveTouchActive = false;
	bMobileLookTouchActive = false;
	MobileMoveFingerIndex = ETouchIndex::Touch1;
	MobileLookFingerIndex = ETouchIndex::Touch2;
	MobileMoveStartPosition = FVector2D::ZeroVector;
	MobileMoveCurrentPosition = FVector2D::ZeroVector;
	MobileLookLastPosition = FVector2D::ZeroVector;
	MobileMoveRadius = 120.0f;
	MobileLookSensitivity = 0.11f;
}

void AFPSArenaPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		FTimerHandle StartupMenuTimerHandle;
		GetWorldTimerManager().SetTimer(StartupMenuTimerHandle, this, &AFPSArenaPlayerController::ShowStartupMainMenu, 0.1f, false);
	}
}

void AFPSArenaPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (IsLocalController())
	{
		SyncMenuWithMatchState();
		UpdateMobileTouchControls(DeltaTime);
	}
}

void AFPSArenaPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputComponent)
	{
		return;
	}

	auto BindPausedKey = [this](const FKey& Key, void (AFPSArenaPlayerController::*Handler)())
	{
		FInputKeyBinding KeyBinding(Key, IE_Pressed);
		KeyBinding.bExecuteWhenPaused = true;
		KeyBinding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, Handler);
		InputComponent->KeyBindings.Add(KeyBinding);
	};

	BindPausedKey(EKeys::Escape, &AFPSArenaPlayerController::HandleEscapePressed);
	BindPausedKey(EKeys::M, &AFPSArenaPlayerController::HandleMainMenuPressed);
	BindPausedKey(EKeys::One, &AFPSArenaPlayerController::HandleMenuChoiceOne);
	BindPausedKey(EKeys::NumPadOne, &AFPSArenaPlayerController::HandleMenuChoiceOne);
	BindPausedKey(EKeys::Two, &AFPSArenaPlayerController::HandleMenuChoiceTwo);
	BindPausedKey(EKeys::NumPadTwo, &AFPSArenaPlayerController::HandleMenuChoiceTwo);
	BindPausedKey(EKeys::Three, &AFPSArenaPlayerController::HandleMenuChoiceThree);
	BindPausedKey(EKeys::NumPadThree, &AFPSArenaPlayerController::HandleMenuChoiceThree);
	BindPausedKey(EKeys::Four, &AFPSArenaPlayerController::HandleMenuChoiceFour);
	BindPausedKey(EKeys::NumPadFour, &AFPSArenaPlayerController::HandleMenuChoiceFour);

	InputComponent->BindKey(EKeys::LeftAlt, IE_Pressed, this, &AFPSArenaPlayerController::ReleasePointer);
	InputComponent->BindKey(EKeys::LeftAlt, IE_Released, this, &AFPSArenaPlayerController::CapturePointer);

	FInputTouchBinding& TouchBinding = InputComponent->BindTouch(IE_Pressed, this, &AFPSArenaPlayerController::HandleTouchPressed);
	TouchBinding.bExecuteWhenPaused = true;

	FInputTouchBinding& TouchMovedBinding = InputComponent->BindTouch(IE_Repeat, this, &AFPSArenaPlayerController::HandleTouchMoved);
	TouchMovedBinding.bExecuteWhenPaused = true;

	FInputTouchBinding& TouchReleasedBinding = InputComponent->BindTouch(IE_Released, this, &AFPSArenaPlayerController::HandleTouchReleased);
	TouchReleasedBinding.bExecuteWhenPaused = true;
}

void AFPSArenaPlayerController::ShowStartupMainMenu()
{
	if (const AFPSArenaGameState* ArenaGameState = GetWorld() ? GetWorld()->GetGameState<AFPSArenaGameState>() : nullptr)
	{
		if (ArenaGameState->IsMatchStarted())
		{
			SyncMenuWithMatchState();
			return;
		}
	}

	UFPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UFPSArenaGameInstance>();
	if (!ArenaGameInstance || !ArenaGameInstance->ShouldShowStartupMainMenu())
	{
		return;
	}

	ShowMainMenu(false);
}

void AFPSArenaPlayerController::SyncMenuWithMatchState()
{
	const auto* State = GetWorld()->GetGameState<AFPSArenaGameState>();
	auto* HUD = Cast<AFPSArenaHUD>(GetHUD());
	if (!State || !HUD || !State->IsMatchStarted()) return;
	if (ObservedRound && ObservedRound != State->GetRoundId())
	{
		HUD->ResetFeedback();
		HideMenus();
		bHandledVictory = false;
	}
	ObservedRound = State->GetRoundId();
	if (State->IsMatchEnded() && !bHandledVictory)
	{
		bHandledVictory = true;
		HUD->ShowVictory();
		if (GetNetMode() == NM_Standalone) SetPause(false);
		SetMenuInput(true);
	}
	if (bHandledReplicatedMatchStart) return;
	bHandledReplicatedMatchStart = true;
	if (UFPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UFPSArenaGameInstance>())
	{
		ArenaGameInstance->MarkGameStartedFromMenu();
	}

	if (AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(GetHUD()))
	{
		if (ArenaHUD->IsMainMenuVisible())
		{
			HideMenus();
		}
	}
}

void AFPSArenaPlayerController::TogglePauseMenu()
{
	AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(GetHUD());
	if (!ArenaHUD)
	{
		return;
	}

	if (ArenaHUD->IsEditingAddress() || ArenaHUD->GetMenuMode() == EFPSArenaMenuMode::Victory) return;
	if (ArenaHUD->IsMenuVisible())
	{
		if (ArenaHUD->IsMainMenuVisible())
		{
			const auto* State = GetWorld()->GetGameState<AFPSArenaGameState>();
			if (!State || !State->IsMatchStarted() || State->IsMatchEnded()) return;
		}
		HideMenus();
		return;
	}
	ArenaHUD->ShowPauseMenu();
	if (GetNetMode() == NM_Standalone) SetPause(true);
	SetMenuInput(true);
}

void AFPSArenaPlayerController::ShowMainMenu(bool bPauseGame)
{
	if (auto* HUD = Cast<AFPSArenaHUD>(GetHUD())) HUD->ShowMainMenu();
	if (GetNetMode() == NM_Standalone) SetPause(bPauseGame);
	SetMenuInput(true);
}

void AFPSArenaPlayerController::HideMenus()
{
	if (auto* HUD = Cast<AFPSArenaHUD>(GetHUD())) HUD->HideMenus();
	if (GetNetMode() == NM_Standalone) SetPause(false);
	SetMenuInput(false);
}

void AFPSArenaPlayerController::SetMenuInput(bool bOpen)
{
	ClearMobileTouch(MobileMoveFingerIndex);
	ClearMobileTouch(MobileLookFingerIndex);
	ResetIgnoreMoveInput();
	ResetIgnoreLookInput();
	SetIgnoreMoveInput(bOpen);
	SetIgnoreLookInput(bOpen);
	bShowMouseCursor = bOpen;
	if (bOpen)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void AFPSArenaPlayerController::ReleasePointer()
{
	if (auto* HUD = Cast<AFPSArenaHUD>(GetHUD()); HUD && !HUD->IsMenuVisible())
	{
		bShowMouseCursor = true;
		SetInputMode(FInputModeGameAndUI());
	}
}

void AFPSArenaPlayerController::CapturePointer()
{
	if (auto* HUD = Cast<AFPSArenaHUD>(GetHUD()); HUD && !HUD->IsMenuVisible())
		SetMenuInput(false);
}

void AFPSArenaPlayerController::ServerRestartArenaMatch_Implementation(int32 ExpectedRound)
{
	if (auto* Mode = GetWorld()->GetAuthGameMode<AFPSArenaGameMode>())
		Mode->RestartArenaMatch(ExpectedRound);
}

void AFPSArenaPlayerController::ServerStartArenaMatch_Implementation()
{
	if (AFPSArenaGameMode* ArenaGameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AFPSArenaGameMode>() : nullptr)
	{
		ArenaGameMode->StartArenaMatch();
	}
}

void AFPSArenaPlayerController::HandleEscapePressed()
{
	TogglePauseMenu();
}

void AFPSArenaPlayerController::HandleMainMenuPressed()
{
	if (auto* HUD = Cast<AFPSArenaHUD>(GetHUD()); HUD && !HUD->IsEditingAddress()) ShowMainMenu(true);
}

void AFPSArenaPlayerController::HandleMenuChoiceOne()
{
	HandleMenuChoice(1);
}

void AFPSArenaPlayerController::HandleMenuChoiceTwo()
{
	HandleMenuChoice(2);
}

void AFPSArenaPlayerController::HandleMenuChoiceThree()
{
	HandleMenuChoice(3);
}

void AFPSArenaPlayerController::HandleMenuChoiceFour()
{
	HandleMenuChoice(4);
}

void AFPSArenaPlayerController::HandleTouchPressed(ETouchIndex::Type FingerIndex, FVector Location)
{
	AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(GetHUD());
	if (!ArenaHUD)
	{
		return;
	}

	const FVector2D ScreenPosition(Location.X, Location.Y);
	if (!ArenaHUD->IsMenuVisible())
	{
		int32 ViewportSizeX = 0;
		int32 ViewportSizeY = 0;
		GetViewportSize(ViewportSizeX, ViewportSizeY);
		const bool bLeftHalf = ViewportSizeX <= 0 || ScreenPosition.X < static_cast<float>(ViewportSizeX) * 0.5f;

		if (bLeftHalf && !bMobileMoveTouchActive)
		{
			bMobileMoveTouchActive = true;
			MobileMoveFingerIndex = FingerIndex;
			MobileMoveStartPosition = ScreenPosition;
			MobileMoveCurrentPosition = ScreenPosition;
		}
		else if (!bMobileLookTouchActive)
		{
			bMobileLookTouchActive = true;
			MobileLookFingerIndex = FingerIndex;
			MobileLookLastPosition = ScreenPosition;

			if (AFPSArenaCharacter* ArenaCharacter = Cast<AFPSArenaCharacter>(GetPawn()))
			{
				ArenaCharacter->RequestFire();
			}
		}
	}
}

void AFPSArenaPlayerController::HandleTouchMoved(ETouchIndex::Type FingerIndex, FVector Location)
{
	if (AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(GetHUD()))
	{
		if (ArenaHUD->IsMenuVisible())
		{
			return;
		}
	}

	const FVector2D ScreenPosition(Location.X, Location.Y);
	if (bMobileMoveTouchActive && FingerIndex == MobileMoveFingerIndex)
	{
		MobileMoveCurrentPosition = ScreenPosition;
		return;
	}

	if (bMobileLookTouchActive && FingerIndex == MobileLookFingerIndex)
	{
		const FVector2D Delta = ScreenPosition - MobileLookLastPosition;
		AddYawInput(Delta.X * MobileLookSensitivity);
		AddPitchInput(-Delta.Y * MobileLookSensitivity);
		MobileLookLastPosition = ScreenPosition;
	}
}

void AFPSArenaPlayerController::HandleTouchReleased(ETouchIndex::Type FingerIndex, FVector Location)
{
	ClearMobileTouch(FingerIndex);
}

void AFPSArenaPlayerController::UpdateMobileTouchControls(float DeltaTime)
{
	if (!bMobileMoveTouchActive)
	{
		return;
	}

	AFPSArenaCharacter* ArenaCharacter = Cast<AFPSArenaCharacter>(GetPawn());
	if (!ArenaCharacter || !ArenaCharacter->IsAlive())
	{
		return;
	}

	const FVector2D RawMove = MobileMoveCurrentPosition - MobileMoveStartPosition;
	if (RawMove.SizeSquared() < FMath::Square(8.0f))
	{
		return;
	}

	FVector2D ClampedMove = RawMove;
	if (ClampedMove.SizeSquared() > FMath::Square(MobileMoveRadius))
	{
		ClampedMove = ClampedMove.GetSafeNormal() * MobileMoveRadius;
	}

	const FVector2D MoveInput = ClampedMove / MobileMoveRadius;
	const FRotator ControlYawRotation(0.0f, GetControlRotation().Yaw, 0.0f);
	const FVector Forward = FRotationMatrix(ControlYawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(ControlYawRotation).GetUnitAxis(EAxis::Y);

	ArenaCharacter->AddMovementInput(Forward, -MoveInput.Y);
	ArenaCharacter->AddMovementInput(Right, MoveInput.X);
}

void AFPSArenaPlayerController::ClearMobileTouch(ETouchIndex::Type FingerIndex)
{
	if (bMobileMoveTouchActive && FingerIndex == MobileMoveFingerIndex)
	{
		bMobileMoveTouchActive = false;
		MobileMoveStartPosition = FVector2D::ZeroVector;
		MobileMoveCurrentPosition = FVector2D::ZeroVector;
	}

	if (bMobileLookTouchActive && FingerIndex == MobileLookFingerIndex)
	{
		bMobileLookTouchActive = false;
		MobileLookLastPosition = FVector2D::ZeroVector;
	}
}

void AFPSArenaPlayerController::HandleMenuChoice(int32 ChoiceIndex)
{
	if (auto* HUD = Cast<AFPSArenaHUD>(GetHUD()); HUD && !HUD->IsEditingAddress())
		ActivateMenuChoice(ChoiceIndex);
}

void AFPSArenaPlayerController::ActivateMenuChoice(int32 ChoiceIndex)
{
	AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(GetHUD());
	if (!ArenaHUD || !ArenaHUD->IsMenuVisible())
	{
		return;
	}

	const auto* State = GetWorld()->GetGameState<AFPSArenaGameState>();
	if (ArenaHUD->GetMenuMode() == EFPSArenaMenuMode::Victory)
	{
		if (ChoiceIndex == 1 && State) ServerRestartArenaMatch(State->GetRoundId());
		if (ChoiceIndex == 2) ShowMainMenu(false);
		return;
	}
	if (ArenaHUD->IsMainMenuVisible())
	{
		if (ChoiceIndex == 1)
		{
			if (UFPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UFPSArenaGameInstance>())
			{
				ArenaGameInstance->MarkGameStartedFromMenu();
			}
			if (State && State->IsMatchEnded())
				ServerRestartArenaMatch(State->GetRoundId());
			else
			{
				HideMenus();
				ServerStartArenaMatch();
			}
		}
		else if (ChoiceIndex == 2)
		{
			if (UFPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UFPSArenaGameInstance>())
			{
				ArenaGameInstance->HostLanGame(TEXT("TestArena"));
			}
		}
		else if (ChoiceIndex == 3)
		{
			if (UFPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UFPSArenaGameInstance>())
			{
				ArenaGameInstance->JoinByIp(ArenaHUD->GetJoinAddress());
			}
		}
		else if (ChoiceIndex == 4)
		{
			ConsoleCommand(TEXT("quit"));
		}
	}
	else if (ArenaHUD->IsPauseMenuVisible())
	{
		if (ChoiceIndex == 1)
		{
			HideMenus();
		}
		else if (ChoiceIndex == 2)
		{
			ShowMainMenu(true);
		}
		else if (ChoiceIndex == 3)
		{
			ConsoleCommand(TEXT("quit"));
		}
	}
}
