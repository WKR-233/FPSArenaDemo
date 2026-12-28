#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateTypes.h"
#include "UObject/StrongObjectPtr.h"

class ATPSArenaHUD;
class ATPSArenaPlayerController;
class AEnemyCharacter;
class SEditableTextBox;
class UTexture2D;
class FShapedTextCache;
enum class ETPSArenaMenuMode : uint8;

class SArenaScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SArenaScreen) {}
		SLATE_ARGUMENT(ATPSArenaHUD*, HUD)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
	virtual void Tick(const FGeometry& Geometry, double Time, float Delta) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Clip,
		FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	FString GetAddress() const;
	bool IsEditingAddress() const;
	void ResetTrails();
	void RotateItem();
	virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent&) override;
	virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
	virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override { DraggedItemIndex = INDEX_NONE; }
private:
	struct FItem
	{
		const TCHAR* Name;
		FIntPoint Pos, Size;
		bool bRotated = false;
		int32 Ammo = INDEX_NONE;
		int32 Count = 0;
		FIntPoint Extent() const { return bRotated ? FIntPoint(Size.Y,Size.X) : Size; }
	};
	TArray<FItem> Items;
	TArray<int32> LastAmmo;
	TArray<FSlateBrush> Icons;
	FIntPoint CursorCell{-1,-1}, GrabCell{0,0};
	int32 DraggedItemIndex = INDEX_NONE;
	bool bDragRotated = false;
	void InitCase();
	void SyncAmmo(const class ATPSArenaCharacter& Pawn);
	void SaveCase() const;
	int32 UnderCursor() const;
	bool Fits(int32 Id,const FItem& Candidate) const;
	FItem Preview() const;
	void PaintCase(const FGeometry&,FSlateWindowElementList&,int32) const;
	struct FHealthTrail
	{
		float Value = 1, Start = 1, Target = 1, Elapsed = 1;
		void Update(float Ratio, float Delta);
	};
	TWeakObjectPtr<ATPSArenaHUD> HUD;
	TSharedPtr<SEditableTextBox> Address;
	FEditableTextBoxStyle EditStyle;
	TStrongObjectPtr<UTexture2D> Vignette;
	FSlateBrush VignetteBrush;
	FHealthTrail HealthTrail;
	TMap<TWeakObjectPtr<AEnemyCharacter>, FHealthTrail> EnemyTrails;
	float WaveProgress = 0;
	float AimFocus = 0;
	double NextLootScan = 0;
	TWeakObjectPtr<class AArenaLoot> ClosestLoot;
	int32 LootCount = 0;
	float LastTextScale = 0.f;
	mutable TMap<FString, TSharedPtr<FShapedTextCache>> TextCaches;
	EVisibility ForMode(ETPSArenaMenuMode Mode) const;
	void Choose(int32 Choice) const;
	TSharedRef<SWidget> BuildMain();
	TSharedRef<SWidget> BuildPause();
	TSharedRef<SWidget> BuildVictory();
	void PaintCombat(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const;
	void PaintMenu(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const;
};
