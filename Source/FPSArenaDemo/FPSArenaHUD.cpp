#include "FPSArenaHUD.h"
#include "CanvasItem.h"
#include "EnemyCharacter.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "FPSArenaCharacter.h"
#include "FPSArenaGameState.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AFPSArenaHUD::AFPSArenaHUD()
{
	LastHitConfirmedTime = -100.0f;
	LastKillConfirmedTime = -100.0f;
	LastPlayerDamagedTime = -100.0f;
	HitMarkerDuration = 0.18f;
	KillMessageDuration = 1.2f;
	DamageOverlayDuration = 0.22f;
	MenuMode = EFPSArenaMenuMode::None;
}

void AFPSArenaHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	const FVector2D Center(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	DrawCrosshair(Center);

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	const float HitAge = Now - LastHitConfirmedTime;
	if (HitAge >= 0.0f && HitAge <= HitMarkerDuration)
	{
		DrawHitMarker(Center, 1.0f - HitAge / HitMarkerDuration);
	}

	const float KillAge = Now - LastKillConfirmedTime;
	if (KillAge >= 0.0f && KillAge <= KillMessageDuration)
	{
		DrawKillMessage(1.0f - KillAge / KillMessageDuration);
	}

	const float DamageAge = Now - LastPlayerDamagedTime;
	if (DamageAge >= 0.0f && DamageAge <= DamageOverlayDuration)
	{
		DrawDamageOverlay(1.0f - DamageAge / DamageOverlayDuration);
	}

	DrawPlayerHealth();
	DrawWaveInfo();
	DrawEnemyOverlays();
	DrawMatchResult();
	DrawPauseButton();
	DrawMenu();
}

void AFPSArenaHUD::NotifyHitConfirmed()
{
	if (GetWorld())
	{
		LastHitConfirmedTime = GetWorld()->GetTimeSeconds();
	}
}

void AFPSArenaHUD::NotifyPlayerDamaged()
{
	if (GetWorld())
	{
		LastPlayerDamagedTime = GetWorld()->GetTimeSeconds();
	}
}

void AFPSArenaHUD::ShowMainMenu()
{
	MenuMode = EFPSArenaMenuMode::Main;
}

void AFPSArenaHUD::ShowPauseMenu()
{
	MenuMode = EFPSArenaMenuMode::Pause;
}

void AFPSArenaHUD::HideMenus()
{
	MenuMode = EFPSArenaMenuMode::None;
}

bool AFPSArenaHUD::TryGetMenuChoiceAtPosition(const FVector2D& ScreenPosition, int32& OutChoiceIndex) const
{
	if (MenuMode == EFPSArenaMenuMode::None)
	{
		return false;
	}

	for (const FMenuButtonHitBox& HitBox : MenuButtonHitBoxes)
	{
		const bool bInsideX = ScreenPosition.X >= HitBox.Position.X && ScreenPosition.X <= HitBox.Position.X + HitBox.Size.X;
		const bool bInsideY = ScreenPosition.Y >= HitBox.Position.Y && ScreenPosition.Y <= HitBox.Position.Y + HitBox.Size.Y;
		if (bInsideX && bInsideY)
		{
			OutChoiceIndex = HitBox.ChoiceIndex;
			return true;
		}
	}

	return false;
}

bool AFPSArenaHUD::IsPauseButtonAtPosition(const FVector2D& ScreenPosition) const
{
	if (MenuMode != EFPSArenaMenuMode::None)
	{
		return false;
	}

	return ScreenPosition.X >= PauseButtonHitBox.Position.X
		&& ScreenPosition.X <= PauseButtonHitBox.Position.X + PauseButtonHitBox.Size.X
		&& ScreenPosition.Y >= PauseButtonHitBox.Position.Y
		&& ScreenPosition.Y <= PauseButtonHitBox.Position.Y + PauseButtonHitBox.Size.Y;
}

void AFPSArenaHUD::NotifyKillConfirmed()
{
	if (GetWorld())
	{
		LastKillConfirmedTime = GetWorld()->GetTimeSeconds();
		if (KillSound)
		{
			UGameplayStatics::PlaySound2D(GetWorld(), KillSound);
		}
	}
}

void AFPSArenaHUD::DrawCrosshair(const FVector2D& Center) const
{
	const FLinearColor CrosshairColor(0.05f, 0.95f, 0.9f, 0.95f);
	const float Gap = 7.0f;
	const float Length = 10.0f;
	const float Thickness = 1.8f;

	FCanvasLineItem TopLine(Center + FVector2D(0.0f, -Gap), Center + FVector2D(0.0f, -Gap - Length));
	FCanvasLineItem BottomLine(Center + FVector2D(0.0f, Gap), Center + FVector2D(0.0f, Gap + Length));
	FCanvasLineItem LeftLine(Center + FVector2D(-Gap, 0.0f), Center + FVector2D(-Gap - Length, 0.0f));
	FCanvasLineItem RightLine(Center + FVector2D(Gap, 0.0f), Center + FVector2D(Gap + Length, 0.0f));

	TopLine.SetColor(CrosshairColor);
	BottomLine.SetColor(CrosshairColor);
	LeftLine.SetColor(CrosshairColor);
	RightLine.SetColor(CrosshairColor);
	TopLine.LineThickness = Thickness;
	BottomLine.LineThickness = Thickness;
	LeftLine.LineThickness = Thickness;
	RightLine.LineThickness = Thickness;

	Canvas->DrawItem(TopLine);
	Canvas->DrawItem(BottomLine);
	Canvas->DrawItem(LeftLine);
	Canvas->DrawItem(RightLine);
}

void AFPSArenaHUD::DrawHitMarker(const FVector2D& Center, float Alpha) const
{
	const FLinearColor HitColor(1.0f, 0.18f, 0.08f, FMath::Clamp(Alpha, 0.0f, 1.0f));
	const float Inner = 11.0f;
	const float Outer = 24.0f;
	const float Thickness = 3.0f;

	const FVector2D Directions[] =
	{
		FVector2D(-1.0f, -1.0f),
		FVector2D(1.0f, -1.0f),
		FVector2D(-1.0f, 1.0f),
		FVector2D(1.0f, 1.0f)
	};

	for (const FVector2D& Direction : Directions)
	{
		const FVector2D UnitDirection = Direction.GetSafeNormal();
		FCanvasLineItem Line(Center + UnitDirection * Inner, Center + UnitDirection * Outer);
		Line.SetColor(HitColor);
		Line.LineThickness = Thickness;
		Canvas->DrawItem(Line);
	}
}

void AFPSArenaHUD::DrawPlayerHealth() const
{
	if (!Canvas || !GetOwningPlayerController())
	{
		return;
	}

	const AFPSArenaCharacter* PlayerCharacter = Cast<AFPSArenaCharacter>(GetOwningPlayerController()->GetPawn());
	if (!PlayerCharacter)
	{
		return;
	}

	const float Health = FMath::Max(PlayerCharacter->GetHealth(), 0.0f);
	const float MaxHealth = FMath::Max(PlayerCharacter->GetMaxHealth(), 1.0f);
	const float HealthRatio = FMath::Clamp(Health / MaxHealth, 0.0f, 1.0f);

	const FVector2D BarPosition(34.0f, Canvas->ClipY - 82.0f);
	const FVector2D BarSize(240.0f, 24.0f);
	const FLinearColor BackColor(0.02f, 0.02f, 0.025f, 0.82f);
	const FLinearColor FillColor = HealthRatio > 0.35f ? FLinearColor(0.0f, 0.85f, 0.25f, 0.95f) : FLinearColor(1.0f, 0.12f, 0.08f, 0.95f);

	FCanvasTileItem BackTile(BarPosition, BarSize, BackColor);
	BackTile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(BackTile);

	FCanvasTileItem FillTile(BarPosition + FVector2D(2.0f, 2.0f), FVector2D((BarSize.X - 4.0f) * HealthRatio, BarSize.Y - 4.0f), FillColor);
	FillTile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(FillTile);

	if (GEngine && GEngine->GetSmallFont())
	{
		const FString HealthText = FString::Printf(TEXT("HP %.0f / %.0f"), Health, MaxHealth);
		FCanvasTextItem TextItem(BarPosition + FVector2D(8.0f, -25.0f), FText::FromString(HealthText), GEngine->GetSmallFont(), FLinearColor::White);
		TextItem.Scale = FVector2D(1.25f, 1.25f);
		TextItem.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(TextItem);
	}
}

void AFPSArenaHUD::DrawPauseButton() const
{
	if (!Canvas || !GEngine || !GEngine->GetMediumFont() || MenuMode != EFPSArenaMenuMode::None)
	{
		PauseButtonHitBox = FMenuButtonHitBox();
		return;
	}

	const FVector2D ButtonPosition(26.0f, 86.0f);
	const FVector2D ButtonSize(138.0f, 48.0f);
	PauseButtonHitBox.Position = ButtonPosition;
	PauseButtonHitBox.Size = ButtonSize;

	FCanvasTileItem ButtonTile(ButtonPosition, ButtonSize, FLinearColor(0.0f, 0.0f, 0.0f, 0.58f));
	ButtonTile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(ButtonTile);

	FCanvasTextItem TextItem(ButtonPosition + FVector2D(28.0f, 11.0f), FText::FromString(TEXT("Pause")), GEngine->GetMediumFont(), FLinearColor(0.1f, 1.0f, 0.65f, 1.0f));
	TextItem.Scale = FVector2D(0.82f, 0.82f);
	TextItem.EnableShadow(FLinearColor::Black);
	Canvas->DrawItem(TextItem);
}

void AFPSArenaHUD::DrawKillMessage(float Alpha) const
{
	if (!Canvas || !GEngine || !GEngine->GetMediumFont())
	{
		return;
	}

	const FLinearColor TextColor(1.0f, 0.18f, 0.08f, FMath::Clamp(Alpha, 0.0f, 1.0f));
	FCanvasTextItem TextItem(FVector2D(Canvas->ClipX * 0.5f - 70.0f, Canvas->ClipY * 0.5f + 58.0f), FText::FromString(TEXT("KILL +1")), GEngine->GetMediumFont(), TextColor);
	TextItem.Scale = FVector2D(1.25f, 1.25f);
	TextItem.EnableShadow(FLinearColor::Black);
	Canvas->DrawItem(TextItem);
}

void AFPSArenaHUD::DrawWaveInfo() const
{
	if (!Canvas || !GEngine || !GEngine->GetSmallFont() || !GetWorld())
	{
		return;
	}

	const AFPSArenaGameState* ArenaGameState = GetWorld()->GetGameState<AFPSArenaGameState>();
	if (!ArenaGameState)
	{
		return;
	}

	const FString WaveText = FString::Printf(TEXT("Wave %d   Team Kills %d/%d"), ArenaGameState->GetWaveNumber(), ArenaGameState->GetTeamKills(), ArenaGameState->GetTargetTeamKills());
	FCanvasTextItem TextItem(FVector2D(34.0f, 32.0f), FText::FromString(WaveText), GEngine->GetSmallFont(), FLinearColor(0.9f, 0.95f, 1.0f, 0.95f));
	TextItem.Scale = FVector2D(1.65f, 1.65f);
	TextItem.EnableShadow(FLinearColor::Black);
	Canvas->DrawItem(TextItem);
}

void AFPSArenaHUD::DrawEnemyOverlays() const
{
	if (!Canvas || !GetOwningPlayerController() || !GEngine || !GEngine->GetSmallFont() || !GetWorld())
	{
		return;
	}

	TArray<AActor*> EnemyActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemyCharacter::StaticClass(), EnemyActors);

	for (AActor* EnemyActor : EnemyActors)
	{
		const AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(EnemyActor);
		if (!Enemy || !Enemy->IsAlive())
		{
			continue;
		}

		const FVector WorldLocation = Enemy->GetActorLocation() + FVector(0.0f, 0.0f, 150.0f);
		FVector2D ScreenPosition;
		if (!GetOwningPlayerController()->ProjectWorldLocationToScreen(WorldLocation, ScreenPosition))
		{
			continue;
		}

		if (ScreenPosition.X < -80.0f || ScreenPosition.X > Canvas->ClipX + 80.0f || ScreenPosition.Y < -80.0f || ScreenPosition.Y > Canvas->ClipY + 80.0f)
		{
			continue;
		}

		const float HealthRatio = FMath::Clamp(Enemy->GetHealthRatio(), 0.0f, 1.0f);
		const FVector2D BarSize(92.0f, 9.0f);
		const FVector2D BarPosition(ScreenPosition.X - BarSize.X * 0.5f, ScreenPosition.Y + 18.0f);
		const FLinearColor FillColor = HealthRatio > 0.6f ? FLinearColor(0.15f, 1.0f, 0.2f, 1.0f) : (HealthRatio > 0.3f ? FLinearColor(1.0f, 0.78f, 0.08f, 1.0f) : FLinearColor(1.0f, 0.12f, 0.08f, 1.0f));

		FCanvasTileItem BackTile(BarPosition, BarSize, FLinearColor(0.0f, 0.0f, 0.0f, 0.82f));
		BackTile.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(BackTile);

		FCanvasTileItem FillTile(BarPosition + FVector2D(2.0f, 2.0f), FVector2D((BarSize.X - 4.0f) * HealthRatio, BarSize.Y - 4.0f), FillColor);
		FillTile.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(FillTile);

		const FString OverlayText = FString::Printf(TEXT("%s  %.0f/%.0f"), *Enemy->GetTacticLabel(), FMath::Max(Enemy->GetHealth(), 0.0f), Enemy->GetMaxHealth());
		FCanvasTextItem TextItem(FVector2D(ScreenPosition.X - 48.0f, ScreenPosition.Y - 8.0f), FText::FromString(OverlayText), GEngine->GetSmallFont(), FLinearColor(1.0f, 1.0f, 1.0f, 1.0f));
		TextItem.Scale = FVector2D(1.25f, 1.25f);
		TextItem.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(TextItem);
	}
}

void AFPSArenaHUD::DrawMatchResult() const
{
	if (!Canvas || !GEngine || !GEngine->GetLargeFont() || !GetWorld())
	{
		return;
	}

	const AFPSArenaGameState* ArenaGameState = GetWorld()->GetGameState<AFPSArenaGameState>();
	if (!ArenaGameState || !ArenaGameState->IsMatchEnded())
	{
		return;
	}

	const FVector2D PanelSize(650.0f, 170.0f);
	const FVector2D PanelPosition(Canvas->ClipX * 0.5f - PanelSize.X * 0.5f, Canvas->ClipY * 0.5f - PanelSize.Y * 0.5f - 110.0f);
	FCanvasTileItem PanelTile(PanelPosition, PanelSize, FLinearColor(0.01f, 0.015f, 0.02f, 0.82f));
	PanelTile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(PanelTile);

	const FString WinnerName = ArenaGameState->GetWinnerName().IsEmpty() ? TEXT("Team") : ArenaGameState->GetWinnerName();
	const FString VictoryText = FString::Printf(TEXT("VICTORY - %s"), *WinnerName);
	FCanvasTextItem TitleItem(PanelPosition + FVector2D(74.0f, 34.0f), FText::FromString(VictoryText), GEngine->GetLargeFont(), FLinearColor(0.1f, 1.0f, 0.55f, 1.0f));
	TitleItem.Scale = FVector2D(1.15f, 1.15f);
	TitleItem.EnableShadow(FLinearColor::Black);
	Canvas->DrawItem(TitleItem);

	if (GEngine->GetSmallFont())
	{
		const FString DetailText = FString::Printf(TEXT("Team Kills %d / %d"), ArenaGameState->GetTeamKills(), ArenaGameState->GetTargetTeamKills());
		FCanvasTextItem DetailItem(PanelPosition + FVector2D(196.0f, 112.0f), FText::FromString(DetailText), GEngine->GetSmallFont(), FLinearColor::White);
		DetailItem.Scale = FVector2D(1.55f, 1.55f);
		DetailItem.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(DetailItem);
	}
}

void AFPSArenaHUD::DrawDamageOverlay(float Alpha) const
{
	if (!Canvas)
	{
		return;
	}

	FCanvasTileItem Overlay(FVector2D::ZeroVector, FVector2D(Canvas->ClipX, Canvas->ClipY), FLinearColor(1.0f, 0.0f, 0.0f, 0.22f * FMath::Clamp(Alpha, 0.0f, 1.0f)));
	Overlay.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Overlay);
}

void AFPSArenaHUD::DrawMenu() const
{
	if (!Canvas || MenuMode == EFPSArenaMenuMode::None)
	{
		MenuButtonHitBoxes.Reset();
		return;
	}

	MenuButtonHitBoxes.Reset();
	const FVector2D PanelSize(620.0f, MenuMode == EFPSArenaMenuMode::Main ? 410.0f : 330.0f);
	const FVector2D PanelPosition(Canvas->ClipX * 0.5f - PanelSize.X * 0.5f, Canvas->ClipY * 0.5f - PanelSize.Y * 0.5f);
	FCanvasTileItem PanelTile(PanelPosition, PanelSize, FLinearColor(0.005f, 0.01f, 0.015f, 0.9f));
	PanelTile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(PanelTile);

	if (MenuMode == EFPSArenaMenuMode::Main)
	{
		DrawMenuLine(TEXT("FPS ARENA DEMO"), PanelPosition + FVector2D(118.0f, 42.0f), 1.35f, FLinearColor(0.1f, 1.0f, 0.65f, 1.0f));
		DrawMenuButton(TEXT("Start Game"), 1, PanelPosition + FVector2D(118.0f, 126.0f), FVector2D(384.0f, 44.0f), 0.98f, FLinearColor::White);
		DrawMenuButton(TEXT("Host LAN Game"), 2, PanelPosition + FVector2D(118.0f, 178.0f), FVector2D(384.0f, 44.0f), 0.98f, FLinearColor::White);
		DrawMenuButton(TEXT("Join 127.0.0.1"), 3, PanelPosition + FVector2D(118.0f, 230.0f), FVector2D(384.0f, 44.0f), 0.98f, FLinearColor::White);
		DrawMenuButton(TEXT("Quit"), 4, PanelPosition + FVector2D(118.0f, 282.0f), FVector2D(384.0f, 44.0f), 0.98f, FLinearColor::White);
		DrawMenuLine(TEXT("Tap a button to select."), PanelPosition + FVector2D(174.0f, 354.0f), 0.82f, FLinearColor(0.75f, 0.82f, 0.9f, 1.0f));
	}
	else
	{
		DrawMenuLine(TEXT("PAUSED"), PanelPosition + FVector2D(222.0f, 44.0f), 1.35f, FLinearColor(0.1f, 1.0f, 0.65f, 1.0f));
		DrawMenuButton(TEXT("Resume"), 1, PanelPosition + FVector2D(132.0f, 124.0f), FVector2D(356.0f, 48.0f), 1.05f, FLinearColor::White);
		DrawMenuButton(TEXT("Main Menu"), 2, PanelPosition + FVector2D(132.0f, 184.0f), FVector2D(356.0f, 48.0f), 1.05f, FLinearColor::White);
		DrawMenuButton(TEXT("Quit"), 3, PanelPosition + FVector2D(132.0f, 244.0f), FVector2D(356.0f, 48.0f), 1.05f, FLinearColor::White);
	}
}

void AFPSArenaHUD::DrawMenuButton(const FString& Text, int32 ChoiceIndex, const FVector2D& Position, const FVector2D& Size, float Scale, const FLinearColor& Color) const
{
	if (!Canvas)
	{
		return;
	}

	FMenuButtonHitBox HitBox;
	HitBox.Position = Position;
	HitBox.Size = Size;
	HitBox.ChoiceIndex = ChoiceIndex;
	MenuButtonHitBoxes.Add(HitBox);

	FCanvasTileItem ButtonTile(Position, Size, FLinearColor(0.04f, 0.08f, 0.09f, 0.88f));
	ButtonTile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(ButtonTile);

	DrawMenuLine(Text, Position + FVector2D(26.0f, 8.0f), Scale, Color);
}

void AFPSArenaHUD::DrawMenuLine(const FString& Text, const FVector2D& Position, float Scale, const FLinearColor& Color) const
{
	if (!Canvas || !GEngine || !GEngine->GetMediumFont())
	{
		return;
	}

	FCanvasTextItem TextItem(Position, FText::FromString(Text), GEngine->GetMediumFont(), Color);
	TextItem.Scale = FVector2D(Scale, Scale);
	TextItem.EnableShadow(FLinearColor::Black);
	Canvas->DrawItem(TextItem);
}
