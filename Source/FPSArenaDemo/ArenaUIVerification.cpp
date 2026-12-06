// Editor-only input and capture hooks for Tools/VerifyArenaUI.py.
#if WITH_EDITOR
#include "FPSArenaHUD.h"
#include "FPSArenaPlayerController.h"
#include "SArenaScreen.h"
#include "Containers/Ticker.h"
#include "Editor.h"
#include "PlayInEditorDataTypes.h"
#include "Input/HittestGrid.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Widgets/SWindow.h"
#include "Widgets/SViewport.h"

namespace
{
TSharedPtr<SWidget> FindVisibleTag(const TSharedRef<SWidget>& Root, FName Tag)
{
	if (!Root->GetVisibility().IsVisible()) return nullptr;
	if (Root->GetTag()==Tag) return Root;
	auto* Children=Root->GetChildren();
	for (int32 I=0;I<Children->Num();++I)
		if (auto Found=FindVisibleTag(Children->GetChildAt(I),Tag)) return Found;
	return nullptr;
}

void VerifyAction(AFPSArenaPlayerController* PC,const TArray<FString>& Args)
{
	auto* HUD = Cast<AFPSArenaHUD>(PC->GetHUD());
	if (!HUD || !HUD->GetArenaScreen() || Args.Num()<1) return;
	auto& App=FSlateApplication::Get();
	auto Screen=HUD->GetArenaScreen().ToSharedRef();
	const FString Value=FString::Join(MakeArrayView(Args).RightChop(1),TEXT(" "));
	if (Args[0]==TEXT("snapshot"))
	{
		UE_LOG(LogTemp,Display,TEXT("UI STATE %s mode=%d editing=%d address=%s fire=%.6f hit=%.6f kill=%.6f damage=%.6f"),
			*PC->GetWorld()->GetPathName(),int32(HUD->GetMenuMode()),HUD->IsEditingAddress(),*HUD->GetJoinAddress(),
			HUD->FireTime,HUD->HitTime,HUD->KillTime,HUD->DamageTime);
	}
	else if (Args[0]==TEXT("capture"))
	{
		TArray<FColor> Pixels;
		FIntVector Extent(0);
		auto Viewport=PC->GetLocalPlayer()->ViewportClient->GetGameViewportWidget();
		if (Viewport && App.TakeScreenshot(Viewport.ToSharedRef(),Pixels,Extent))
		{
			for (auto& Color:Pixels) Color.A=255;
			TArray64<uint8> Png;
			FImageUtils::PNGCompressImageArray(Extent.X,Extent.Y,Pixels,Png);
			const FString Dir=FPaths::ProjectDir()/TEXT("Docs/Screenshots/UI");
			IFileManager::Get().MakeDirectory(*Dir,true);
			const FString Path=Dir/(FPaths::GetBaseFilename(Value)+TEXT(".png"));
			if (FFileHelper::SaveArrayToFile(Png,*Path))
				UE_LOG(LogTemp,Display,TEXT("UI CAPTURE %s %dx%d"),*Path,Extent.X,Extent.Y);
		}
	}
	else if (Args[0]==TEXT("type"))
	{
		if (!HUD->IsEditingAddress()) return;
		for (TCHAR Ch:Value) App.ProcessKeyCharEvent(FCharacterEvent(Ch,FModifierKeysState(),0,false));
	}
	else if (Args[0]==TEXT("click"))
	{
		const auto Target=FindVisibleTag(Screen,FName(*Value));
		FWidgetPath TargetPath;
		if (!Target || !App.GeneratePathToWidgetUnchecked(Target.ToSharedRef(),TargetPath))
		{
			UE_LOG(LogTemp,Warning,TEXT("UI target missing: %s"),*Value);
			return;
		}
		const FGeometry& G=TargetPath.Widgets.Last().Geometry;
		const FVector2D Pos=G.LocalToAbsolute(G.GetLocalSize()*.5);
		auto Hits=TargetPath.GetWindow()->GetHittestGrid().GetBubblePath(Pos,0.f,false);
		const FWidgetPath Path(Hits);
		if (!Path.ContainsWidget(Target.Get()))
		{
			UE_LOG(LogTemp,Warning,TEXT("UI target failed hit test: %s"),*Value);
			return;
		}
		const TSet<FKey> Down{EKeys::LeftMouseButton}, Up;
		FPointerEvent Press(0,Pos,Pos,Down,EKeys::LeftMouseButton,0,FModifierKeysState());
		FPointerEvent Release(0,Pos,Pos,Up,EKeys::LeftMouseButton,0,FModifierKeysState());
		App.RoutePointerMoveEvent(Path,Release,false);
		App.RoutePointerDownEvent(Path,Press);
		App.RoutePointerUpEvent(Path,Release);
		UE_LOG(LogTemp,Display,TEXT("UI CLICK %s %s"),*PC->GetWorld()->GetPathName(),*Value);
	}
}
FAutoConsoleCommand StartUIPlay(TEXT("Arena.UI.Play"),TEXT("Open floating PIE for UI verification"),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		if (!GEditor || GEditor->PlayWorld) return;
		FRequestPlaySessionParams Params;
		Params.WorldType = EPlaySessionWorldType::PlayInEditor;
		GEditor->RequestPlaySession(Params);
	}));
FAutoConsoleCommandWithWorldAndArgs VerifyUI(TEXT("Arena.UI.Verify"),TEXT("Arena UI regression input and viewport capture"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
	{
		if (!World || World->WorldType!=EWorldType::PIE) return;
		TWeakObjectPtr<AFPSArenaPlayerController> Weak=Cast<AFPSArenaPlayerController>(World->GetFirstPlayerController());
		// Process outside Python's editor execution guard so real RPC dispatch is exercised.
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak,Args](float)
		{
			if (Weak.IsValid()) VerifyAction(Weak.Get(),Args);
			return false;
		}));
	}));
}
#endif
