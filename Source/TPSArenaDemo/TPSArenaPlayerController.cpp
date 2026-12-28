#include "TPSArenaPlayerController.h"
#include "TPSArenaGameInstance.h"
#include "TPSArenaCharacter.h"
#include "TPSArenaGameMode.h"
#include "TPSArenaGameState.h"
#include "TPSArenaHUD.h"
#include "SArenaScreen.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ATPSArenaPlayerController::ATPSArenaPlayerController()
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

void ATPSArenaPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		FTimerHandle StartupMenuTimerHandle;
		GetWorldTimerManager().SetTimer(StartupMenuTimerHandle, this, &ATPSArenaPlayerController::ShowStartupMainMenu, 0.1f, false);
	}
}

void ATPSArenaPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (IsLocalController())
	{
		SyncMenuWithMatchState();
		UpdateMobileTouchControls(DeltaTime);
	}
}

void ATPSArenaPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputComponent)
	{
		return;
	}

	auto BindPausedKey = [this](const FKey& Key, auto Handler, auto... Args)
	{
		FInputKeyBinding KeyBinding(Key, IE_Pressed);
		KeyBinding.bExecuteWhenPaused = true;
		KeyBinding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, Handler, Args...);
		InputComponent->KeyBindings.Add(KeyBinding);
	};

	BindPausedKey(EKeys::Escape, &ATPSArenaPlayerController::HandleEscapePressed);
	BindPausedKey(EKeys::B, &ATPSArenaPlayerController::ToggleCase);
	BindPausedKey(EKeys::R, &ATPSArenaPlayerController::HandleReloadOrRotate);
	BindPausedKey(EKeys::M, &ATPSArenaPlayerController::HandleMainMenuPressed);
	const FKey Digits[] = {EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
	const FKey Pad[] = {EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix};
	for (int32 I=0; I<UE_ARRAY_COUNT(Digits); ++I)
	{
		BindPausedKey(Digits[I], &ATPSArenaPlayerController::HandleNumberKey, I + 1);
		BindPausedKey(Pad[I], &ATPSArenaPlayerController::HandleNumberKey, I + 1);
	}

	InputComponent->BindKey(EKeys::LeftAlt, IE_Pressed, this, &ATPSArenaPlayerController::ReleasePointer);
	InputComponent->BindKey(EKeys::LeftAlt, IE_Released, this, &ATPSArenaPlayerController::CapturePointer);

	FInputTouchBinding& TouchBinding = InputComponent->BindTouch(IE_Pressed, this, &ATPSArenaPlayerController::HandleTouchPressed);
	TouchBinding.bExecuteWhenPaused = true;

	FInputTouchBinding& TouchMovedBinding = InputComponent->BindTouch(IE_Repeat, this, &ATPSArenaPlayerController::HandleTouchMoved);
	TouchMovedBinding.bExecuteWhenPaused = true;

	FInputTouchBinding& TouchReleasedBinding = InputComponent->BindTouch(IE_Released, this, &ATPSArenaPlayerController::HandleTouchReleased);
	TouchReleasedBinding.bExecuteWhenPaused = true;
}

void ATPSArenaPlayerController::ShowStartupMainMenu()
{
	if (const ATPSArenaGameState* ArenaGameState = GetWorld() ? GetWorld()->GetGameState<ATPSArenaGameState>() : nullptr)
	{
		if (ArenaGameState->IsMatchStarted())
		{
			SyncMenuWithMatchState();
			return;
		}
	}

	UTPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UTPSArenaGameInstance>();
	if (!ArenaGameInstance || !ArenaGameInstance->ShouldShowStartupMainMenu())
	{
		return;
	}

	ShowMainMenu(false);
}

void ATPSArenaPlayerController::SyncMenuWithMatchState()
{
	const auto* State = GetWorld()->GetGameState<ATPSArenaGameState>();
	auto* HUD = Cast<ATPSArenaHUD>(GetHUD());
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
	if (UTPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UTPSArenaGameInstance>())
	{
		ArenaGameInstance->MarkGameStartedFromMenu();
	}

	if (ATPSArenaHUD* ArenaHUD = Cast<ATPSArenaHUD>(GetHUD()))
	{
		if (ArenaHUD->IsMainMenuVisible())
		{
			HideMenus();
		}
	}
}

void ATPSArenaPlayerController::ToggleCase()
{
	auto* ArenaHUD = Cast<ATPSArenaHUD>(GetHUD());
	if (!ArenaHUD) return;

	if (ArenaHUD->GetMenuMode() == ETPSArenaMenuMode::Case)
	{
		HideMenus();
		return;
	}

	const auto* CharacterPawn = GetPawn<ATPSArenaCharacter>();
	if (ArenaHUD->IsMenuVisible() || !CharacterPawn || !CharacterPawn->IsAlive()) return;

	ArenaHUD->ShowCase();
	if (GetNetMode() == NM_Standalone) SetPause(true);
	SetMenuInput(true);
}

void ATPSArenaPlayerController::HandleReloadOrRotate()
{
	auto* ArenaHUD = Cast<ATPSArenaHUD>(GetHUD());
	if (!ArenaHUD) return;

	if (ArenaHUD->GetMenuMode() == ETPSArenaMenuMode::Case)
	{
		if (auto Screen = ArenaHUD->GetArenaScreen()) Screen->RotateItem();
	}
	else if (!ArenaHUD->IsMenuVisible())
	{
		if (auto* CharacterPawn = GetPawn<ATPSArenaCharacter>()) CharacterPawn->ServerReload();
	}
}

void ATPSArenaPlayerController::TogglePauseMenu()
{
	ATPSArenaHUD* ArenaHUD = Cast<ATPSArenaHUD>(GetHUD());
	if (!ArenaHUD)
	{
		return;
	}

	if (ArenaHUD->IsEditingAddress() || ArenaHUD->GetMenuMode() == ETPSArenaMenuMode::Victory) return;
	if (ArenaHUD->IsMenuVisible())
	{
		if (ArenaHUD->IsMainMenuVisible())
		{
			const auto* State = GetWorld()->GetGameState<ATPSArenaGameState>();
			if (!State || !State->IsMatchStarted() || State->IsMatchEnded()) return;
		}
		HideMenus();
		return;
	}
	ArenaHUD->ShowPauseMenu();
	if (GetNetMode() == NM_Standalone) SetPause(true);
	SetMenuInput(true);
}

void ATPSArenaPlayerController::ShowMainMenu(bool bPauseGame)
{
	if (auto* HUD = Cast<ATPSArenaHUD>(GetHUD())) HUD->ShowMainMenu();
	if (GetNetMode() == NM_Standalone) SetPause(bPauseGame);
	SetMenuInput(true);
}

void ATPSArenaPlayerController::HideMenus()
{
	if (auto* HUD = Cast<ATPSArenaHUD>(GetHUD())) HUD->HideMenus();
	if (GetNetMode() == NM_Standalone) SetPause(false);
	SetMenuInput(false);
}

void ATPSArenaPlayerController::SetMenuInput(bool bOpen)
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

void ATPSArenaPlayerController::ReleasePointer()
{
	if (auto* HUD = Cast<ATPSArenaHUD>(GetHUD()); HUD && !HUD->IsMenuVisible())
	{
		bShowMouseCursor = true;
		SetInputMode(FInputModeGameAndUI());
	}
}

void ATPSArenaPlayerController::CapturePointer()
{
	if (auto* HUD = Cast<ATPSArenaHUD>(GetHUD()); HUD && !HUD->IsMenuVisible())
		SetMenuInput(false);
}

void ATPSArenaPlayerController::ServerRestartArenaMatch_Implementation(int32 ExpectedRound)
{
	if (auto* Mode = GetWorld()->GetAuthGameMode<ATPSArenaGameMode>())
		Mode->RestartArenaMatch(ExpectedRound);
}

void ATPSArenaPlayerController::ServerStartArenaMatch_Implementation()
{
	if (ATPSArenaGameMode* ArenaGameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ATPSArenaGameMode>() : nullptr)
	{
		ArenaGameMode->StartArenaMatch();
	}
}

void ATPSArenaPlayerController::HandleEscapePressed()
{
	TogglePauseMenu();
}

void ATPSArenaPlayerController::HandleMainMenuPressed()
{
	if (auto* HUD = Cast<ATPSArenaHUD>(GetHUD()); HUD && !HUD->IsEditingAddress()) ShowMainMenu(true);
}

void ATPSArenaPlayerController::HandleTouchPressed(ETouchIndex::Type FingerIndex, FVector Location)
{
	ATPSArenaHUD* ArenaHUD = Cast<ATPSArenaHUD>(GetHUD());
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

			if (ATPSArenaCharacter* ArenaCharacter = Cast<ATPSArenaCharacter>(GetPawn()))
			{
				ArenaCharacter->RequestFire();
			}
		}
	}
}

void ATPSArenaPlayerController::HandleTouchMoved(ETouchIndex::Type FingerIndex, FVector Location)
{
	if (ATPSArenaHUD* ArenaHUD = Cast<ATPSArenaHUD>(GetHUD()))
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

void ATPSArenaPlayerController::HandleTouchReleased(ETouchIndex::Type FingerIndex, FVector Location)
{
	ClearMobileTouch(FingerIndex);
}

void ATPSArenaPlayerController::UpdateMobileTouchControls(float DeltaTime)
{
	if (!bMobileMoveTouchActive)
	{
		return;
	}

	ATPSArenaCharacter* ArenaCharacter = Cast<ATPSArenaCharacter>(GetPawn());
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

void ATPSArenaPlayerController::ClearMobileTouch(ETouchIndex::Type FingerIndex)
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

void ATPSArenaPlayerController::HandleNumberKey(int32 Number)
{
	const auto* ArenaHUD = Cast<ATPSArenaHUD>(GetHUD());
	if (!ArenaHUD || ArenaHUD->IsEditingAddress()) return;

	if (ArenaHUD->IsMenuVisible())
	{
		ActivateMenuChoice(Number);
	}
	else if (auto* CharacterPawn = GetPawn<ATPSArenaCharacter>())
	{
		CharacterPawn->ServerUseItem(Number - 1);
	}
}

void ATPSArenaPlayerController::ActivateMenuChoice(int32 ChoiceIndex)
{
	ATPSArenaHUD* ArenaHUD = Cast<ATPSArenaHUD>(GetHUD());
	if (!ArenaHUD || !ArenaHUD->IsMenuVisible())
	{
		return;
	}

	const auto* State = GetWorld()->GetGameState<ATPSArenaGameState>();
	if (ArenaHUD->GetMenuMode() == ETPSArenaMenuMode::Victory)
	{
		if (ChoiceIndex == 1 && State) ServerRestartArenaMatch(State->GetRoundId());
		if (ChoiceIndex == 2) ShowMainMenu(false);
		return;
	}
	if (ArenaHUD->IsMainMenuVisible())
	{
		if (GetNetMode() == NM_Standalone && (ChoiceIndex == 5 || (ChoiceIndex == 1 && State && State->bParkourTest)))
		{
			GetGameInstance<UTPSArenaGameInstance>()->MarkGameStartedFromMenu();
			HideMenus();
			UGameplayStatics::OpenLevel(this, TEXT("TestArena"), true, ChoiceIndex == 5 ? TEXT("ParkourTest") : TEXT(""));
			return;
		}
		if (ChoiceIndex == 1)
		{
			if (UTPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UTPSArenaGameInstance>())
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
			if (UTPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UTPSArenaGameInstance>())
			{
				ArenaGameInstance->HostLanGame(TEXT("TestArena"));
			}
		}
		else if (ChoiceIndex == 3)
		{
			if (UTPSArenaGameInstance* ArenaGameInstance = GetGameInstance<UTPSArenaGameInstance>())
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
