#include "TPSArenaHUD.h"
#include "SArenaScreen.h"
#include "ArenaCase.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/UserInterfaceSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

ATPSArenaHUD::ATPSArenaHUD()
{
	for (int32 I=0; I<=ArenaCase::GunCount; ++I)
	{
		const TCHAR Id = I==ArenaCase::GunCount ? 'x' : ArenaCase::Guns[I].AssetId;
		ConstructorHelpers::FObjectFinder<UTexture2D> Icon(*FString::Printf(TEXT("/Game/Art/Case/T_Case_%c"),Id));
		CaseIcons.Add(Icon.Object);
	}
}

void ATPSArenaHUD::DrawHUD()
{
	Super::DrawHUD();
	if (PlayerLayer.IsValid() || !PlayerOwner) return;
	ULocalPlayer* Local = PlayerOwner->GetLocalPlayer();
	if (!Local || !Local->ViewportClient) return;
	LayerOwner = Local;
	Viewport = Local->ViewportClient;
	SAssignNew(Screen, SArenaScreen).HUD(this);
	PlayerLayer = SNew(SSafeZone).Visibility(EVisibility::SelfHitTestInvisible)
	[
		SNew(SDPIScaler).Visibility(EVisibility::SelfHitTestInvisible)
		.DPIScale_Lambda([WeakLocal = LayerOwner]()
		{
			auto* LP = WeakLocal.Get();
			if (!LP || !LP->ViewportClient) return 1.f;
			FVector2D Pixels;
			LP->ViewportClient->GetViewportSize(Pixels);
			const float Scale = FMath::Min(Pixels.X * LP->Size.X / 1100.f, Pixels.Y * LP->Size.Y / 660.f);
			const float LayerScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(Pixels.IntPoint());
			return FMath::Clamp(Scale, 0.35f, 3.f) / FMath::Max(LayerScale, 0.1f);
		}) [ Screen.ToSharedRef() ]
	];
	Viewport->AddViewportWidgetForPlayer(Local, PlayerLayer.ToSharedRef(), 10);
}

void ATPSArenaHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Viewport.IsValid() && LayerOwner.IsValid() && PlayerLayer.IsValid())
		Viewport->RemoveViewportWidgetForPlayer(LayerOwner.Get(), PlayerLayer.ToSharedRef());
	PlayerLayer.Reset();
	Screen.Reset();
	Super::EndPlay(Reason);
}

FString ATPSArenaHUD::GetJoinAddress() const { return Screen ? Screen->GetAddress() : TEXT("127.0.0.1"); }
bool ATPSArenaHUD::IsEditingAddress() const { return IsMainMenuVisible() && Screen && Screen->IsEditingAddress(); }
void ATPSArenaHUD::NotifyFired() { FireTime = FPlatformTime::Seconds(); }
void ATPSArenaHUD::NotifyHitConfirmed() { HitTime = FPlatformTime::Seconds(); }
void ATPSArenaHUD::NotifyPlayerDamaged() { DamageTime = FPlatformTime::Seconds(); }
void ATPSArenaHUD::NotifyKillConfirmed()
{
	KillTime = FPlatformTime::Seconds();
	if (KillSound) UGameplayStatics::PlaySound2D(this, KillSound);
}
void ATPSArenaHUD::ResetFeedback()
{
	HitTime = KillTime = DamageTime = FireTime = -100.;
	if (Screen) Screen->ResetTrails();
}
