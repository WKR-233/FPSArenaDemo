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

	FInputKeyBinding PointerBinding(EKeys::LeftMouseButton, IE_Pressed);
	PointerBinding.bExecuteWhenPaused = true;
	PointerBinding.bConsumeInput = false;
	PointerBinding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &AFPSArenaPlayerController::HandlePointerPressed);
	InputComponent->KeyBindings.Add(PointerBinding);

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
	if (bHandledReplicatedMatchStart)
	{
		return;
	}

	const AFPSArenaGameState* ArenaGameState = GetWorld() ? GetWorld()->GetGameState<AFPSArenaGameState>() : nullptr;
	if (!ArenaGameState || !ArenaGameState->IsMatchStarted())
	{
		return;
	}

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

	if (ArenaHUD->IsMenuVisible())
	{
		HideMenus();
	}
	else
	{
		ClearMobileTouch(MobileMoveFingerIndex);
		ClearMobileTouch(MobileLookFingerIndex);
		ArenaHUD->ShowPauseMenu();
		SetPause(true);
		SetIgnoreMoveInput(true);
		SetIgnoreLookInput(true);
		bShowMouseCursor = true;
		bEnableClickEvents = true;
		bEnableMouseOverEvents = true;

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
	}
}

void AFPSArenaPlayerController::ShowMainMenu(bool bPauseGame)
{
	ClearMobileTouch(MobileMoveFingerIndex);
	ClearMobileTouch(MobileLookFingerIndex);

	if (AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(GetHUD()))
	{
		ArenaHUD->ShowMainMenu();
	}

	SetPause(bPauseGame);
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
}

void AFPSArenaPlayerController::HideMenus()
{
	ClearMobileTouch(MobileMoveFingerIndex);
	ClearMobileTouch(MobileLookFingerIndex);

	if (AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(GetHUD()))
	{
		ArenaHUD->HideMenus();
	}

	SetPause(false);
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;

	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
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
	ShowMainMenu(true);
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

void AFPSArenaPlayerController::HandlePointerPressed()
{
	AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(GetHUD());
	if (!ArenaHUD)
	{
		return;
	}

	FVector2D ScreenPosition;
	if (!GetPointerScreenPosition(ScreenPosition))
	{
		if (!ArenaHUD->IsMenuVisible())
		{
			if (AFPSArenaCharacter* ArenaCharacter = Cast<AFPSArenaCharacter>(GetPawn()))
			{
				ArenaCharacter->RequestFire();
			}
		}
		return;
	}

	int32 ChoiceIndex = 0;
	if (ArenaHUD->TryGetMenuChoiceAtPosition(ScreenPosition, ChoiceIndex))
	{
		HandleMenuChoice(ChoiceIndex);
		return;
	}

	if (ArenaHUD->IsPauseButtonAtPosition(ScreenPosition))
	{
		TogglePauseMenu();
		return;
	}

	if (!ArenaHUD->IsMenuVisible())
	{
		if (AFPSArenaCharacter* ArenaCharacter = Cast<AFPSArenaCharacter>(GetPawn()))
		{
			ArenaCharacter->RequestFire();
		}
	}
}

void AFPSArenaPlayerController::HandleTouchPressed(ETouchIndex::Type FingerIndex, FVector Location)
{
	AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(GetHUD());
	if (!ArenaHUD)
	{
		return;
	}

	const FVector2D ScreenPosition(Location.X, Location.Y);
	int32 ChoiceIndex = 0;
	if (ArenaHUD->TryGetMenuChoiceAtPosition(ScreenPosition, ChoiceIndex))
	{
		HandleMenuChoice(ChoiceIndex);
		return;
	}

	if (ArenaHUD->IsPauseButtonAtPosition(ScreenPosition))
	{
		TogglePauseMenu();
		return;
	}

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

bool AFPSArenaPlayerController::GetPointerScreenPosition(FVector2D& OutScreenPosition)
{
	float LocationX = 0.0f;
	float LocationY = 0.0f;
	bool bPressed = false;
	GetInputTouchState(ETouchIndex::Touch1, LocationX, LocationY, bPressed);
	if (bPressed)
	{
		OutScreenPosition = FVector2D(LocationX, LocationY);
		return true;
	}

	if (GetMousePosition(LocationX, LocationY) && LocationX >= 0.0f && LocationY >= 0.0f)
	{
		OutScreenPosition = FVector2D(LocationX, LocationY);
		return true;
	}

	return false;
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
	AFPSArenaHUD* ArenaHUD = Cast<AFPSArenaHUD>(GetHUD());
	if (!ArenaHUD || !ArenaHUD->IsMenuVisible())
	{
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
			HideMenus();
			ServerStartArenaMatch();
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
				ArenaGameInstance->JoinByIp(TEXT("127.0.0.1"));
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
