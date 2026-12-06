#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateTypes.h"
#include "UObject/StrongObjectPtr.h"

class AFPSArenaHUD;
class AFPSArenaPlayerController;
class AEnemyCharacter;
class SEditableTextBox;
class UTexture2D;
class FShapedTextCache;
enum class EFPSArenaMenuMode : uint8;

class SArenaScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SArenaScreen) {}
		SLATE_ARGUMENT(AFPSArenaHUD*, HUD)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
	virtual void Tick(const FGeometry& Geometry, double Time, float Delta) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Clip,
		FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	FString GetAddress() const;
	bool IsEditingAddress() const;
	void ResetTrails();
private:
	struct FHealthTrail
	{
		float Value = 1, Start = 1, Target = 1, Elapsed = 1;
		void Update(float Ratio, float Delta);
	};
	TWeakObjectPtr<AFPSArenaHUD> HUD;
	TSharedPtr<SEditableTextBox> Address;
	FEditableTextBoxStyle EditStyle;
	TStrongObjectPtr<UTexture2D> Vignette;
	FSlateBrush VignetteBrush;
	FHealthTrail HealthTrail;
	TMap<TWeakObjectPtr<AEnemyCharacter>, FHealthTrail> EnemyTrails;
	float WaveProgress = 0;
	float LastTextScale = 0.f;
	mutable TMap<FString, TSharedPtr<FShapedTextCache>> TextCaches;
	EVisibility ForMode(EFPSArenaMenuMode Mode) const;
	void Choose(int32 Choice) const;
	TSharedRef<SWidget> BuildMain();
	TSharedRef<SWidget> BuildPause();
	TSharedRef<SWidget> BuildVictory();
	void PaintCombat(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const;
	void PaintMenu(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const;
};
