#include "SArenaScreen.h"
#include "TPSArenaHUD.h"
#include "TPSArenaPlayerController.h"
#include "TPSArenaGameState.h"
#include "Engine/Texture2D.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "ArenaUIStyle.h"
#include "Framework/Application/SlateApplication.h"

using namespace ArenaUI;

namespace
{
enum class EButtonLook { Primary, Ghost, Outline, Quit, Pause };

class SArenaButton : public SButton
{
public:
	SLATE_BEGIN_ARGS(SArenaButton) : _Look(EButtonLook::Ghost), _Left(false) {}
		SLATE_ARGUMENT(FString, Label)
		SLATE_ARGUMENT(EButtonLook, Look)
		SLATE_ARGUMENT(bool, Left)
		SLATE_EVENT(FOnClicked, Action)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args)
	{
		Look = Args._Look;
		bSlide = Args._Left;
		const bool bPrimary = Look == EButtonLook::Primary;
		const bool bPause = Look == EButtonLook::Pause;
		FLinearColor Normal = FLinearColor::Transparent;
		FLinearColor Hover = White.CopyWithNewOpacity(.12f);
		if (bPrimary)
		{
			Normal = White;
			Hover = FLinearColor::White;
		}
		else if (bPause)
		{
			Normal = Charcoal.CopyWithNewOpacity(.34f);
			Hover = Charcoal.CopyWithNewOpacity(.55f);
		}
		const float Border = Look == EButtonLook::Outline ? 1.f : 0.f;
		Skin.SetNormal(FSlateRoundedBoxBrush(Normal, 6.f, White.CopyWithNewOpacity(.20f), Border));
		Skin.SetHovered(FSlateRoundedBoxBrush(Hover, 6.f, White.CopyWithNewOpacity(.32f), Border));
		Skin.SetPressed(Skin.Hovered);
		Skin.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
		TSharedRef<SWidget> Content = SNew(STextBlock)
			.Font(Font(11, bPrimary ? TEXT("Bold") : TEXT("Medium"), 125))
			.Text(FText::FromString(Args._Label))
			.ColorAndOpacity_Lambda([this]() -> FSlateColor {
				if (Look == EButtonLook::Primary) return Charcoal;
				if (Look == EButtonLook::Quit) return IsHovered() ? Red : White.CopyWithNewOpacity(.62f);
				return White;
			});
		if (bPause)
		{
			auto Stroke = []() -> TSharedRef<SWidget> {
				return SNew(SBox).WidthOverride(2).HeightOverride(10)
				[ SNew(SBorder).Padding(0).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(White) ];
			};
			Content = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Stroke()]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(3,0,8,0)[Stroke()]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Content];
		}
		SButton::Construct(SButton::FArguments().ButtonStyle(&Skin)
			.HAlign(Args._Left ? HAlign_Left : HAlign_Center).VAlign(VAlign_Center)
			.ContentPadding(FMargin(16,0)).OnClicked(Args._Action)[Content]);
	}
	virtual void Tick(const FGeometry& Geometry, double Time, float Delta) override
	{
		SButton::Tick(Geometry, Time, Delta);
		if (bSlide)
		{
			float Next = FMath::FInterpTo(Slide, IsHovered() ? 4.f : 0.f, Delta, 18.f);
			if (!FMath::IsNearlyEqual(Next, Slide))
			{
				Slide = Next;
				SetRenderTransform(FSlateRenderTransform(FVector2f(Slide, 0)));
			}
		}
	}
private:
	FButtonStyle Skin;
	EButtonLook Look;
	bool bSlide = false;
	float Slide = 0;
};

TSharedRef<SWidget> Button(FString Label, EButtonLook Look, FSimpleDelegate Action, bool bLeft = false, float Height = 44)
{
	const FName Id = Look == EButtonLook::Pause ? FName(TEXT("PAUSE")) : FName(*Label);
	return SNew(SBox).HeightOverride(Height)
	[ SNew(SArenaButton).Tag(Id).Label(Label).Look(Look).Left(bLeft)
	  .Action_Lambda([Action]() { Action.ExecuteIfBound(); return FReply::Handled(); }) ];
}
TSharedRef<SWidget> Rule()
{
	return SNew(SBox).HeightOverride(1).Visibility(EVisibility::HitTestInvisible)
	[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(White.CopyWithNewOpacity(.18f)) ];
}
}

void SArenaScreen::Construct(const FArguments& Args)
{
	HUD = Args._HUD;
	SetVisibility(EVisibility::SelfHitTestInvisible);
	SetCanTick(true);
	ForceVolatile(true);
	constexpr int32 Side = 128;
	TArray64<uint8> Mask;
	Mask.SetNumUninitialized(Side * Side * 4);
	for (int32 Y=0; Y<Side; ++Y)
	{
		for (int32 X=0; X<Side; ++X)
		{
			const float Radius = FVector2D((X+.5f)*2/Side-1, (Y+.5f)*2/Side-1).Size();
			const int32 Offset = (Y*Side+X)*4;
			Mask[Offset] = Mask[Offset+1] = Mask[Offset+2] = 255;
			Mask[Offset+3] = FMath::RoundToInt(255*FMath::SmoothStep(.54f, 1.33f, Radius));
		}
	}
	Vignette.Reset(UTexture2D::CreateTransient(Side, Side, PF_B8G8R8A8, NAME_None, Mask));
	Vignette->UpdateResource();
	VignetteBrush.SetResourceObject(Vignette.Get());
	VignetteBrush.DrawAs = ESlateBrushDrawType::Image;
	InitCase();
	ChildSlot
	[
		SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot()
		[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBrush"))
		  .Visibility_Lambda([this](){ return HUD.IsValid() && HUD->GetMenuMode()==ETPSArenaMenuMode::Case
		      ? EVisibility::Visible : EVisibility::Collapsed; }) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(48,0,0,0)
		[ SNew(SBox).WidthOverride(292).Visibility(this,&SArenaScreen::ForMode, ETPSArenaMenuMode::Main)[BuildMain()] ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0,52,0,0)
		[ SNew(SBox).WidthOverride(320).Visibility(this,&SArenaScreen::ForMode, ETPSArenaMenuMode::Pause)[BuildPause()] ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(TAttribute<FMargin>::CreateLambda([this]() {
			const auto* State = HUD.IsValid() ? HUD->GetWorld()->GetGameState<ATPSArenaGameState>() : nullptr;
			return FMargin(0, 44 + 30 * (State ? State->PlayerArray.Num() : 0), 0, 0);
		}))
		[ SNew(SBox).WidthOverride(460).Visibility(this,&SArenaScreen::ForMode, ETPSArenaMenuMode::Victory)[BuildVictory()] ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,22,26,0)
		[ SNew(SBox).Visibility(this,&SArenaScreen::ForMode, ETPSArenaMenuMode::None)
		  [Button(TEXT("PAUSE"), EButtonLook::Pause, FSimpleDelegate::CreateLambda([this]() {
			if (HUD.IsValid()) if (auto* PC=Cast<ATPSArenaPlayerController>(HUD->GetOwningPlayerController())) PC->TogglePauseMenu();
		  }), false, 36)] ]
	];
}

EVisibility SArenaScreen::ForMode(ETPSArenaMenuMode Mode) const
{
	return HUD.IsValid() && HUD->GetMenuMode()==Mode ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
}
void SArenaScreen::Choose(int32 Choice) const
{
	if (HUD.IsValid()) if (auto* PC=Cast<ATPSArenaPlayerController>(HUD->GetOwningPlayerController())) PC->ActivateMenuChoice(Choice);
}
FString SArenaScreen::GetAddress() const
{
	FString IP = Address->GetText().ToString().TrimStartAndEnd();
	return IP.IsEmpty() ? TEXT("127.0.0.1") : IP;
}
bool SArenaScreen::IsEditingAddress() const
{
	return Address && (Address->HasKeyboardFocus() || Address->HasFocusedDescendants());
}
TSharedRef<SWidget> SArenaScreen::BuildMain()
{
	auto Action = [this](int32 Id) { return FSimpleDelegate::CreateSP(this,&SArenaScreen::Choose,Id); };
	EditStyle = FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
	EditStyle.TextStyle.SetSelectedBackgroundColor(White.CopyWithNewOpacity(.25f));
	const FSlateNoResource NoBox;
	EditStyle.SetBackgroundImageNormal(NoBox).SetBackgroundImageHovered(NoBox).SetBackgroundImageFocused(NoBox);
	return SNew(SVerticalBox)
	+ SVerticalBox::Slot().AutoHeight()[Button(TEXT("START GAME"),EButtonLook::Primary,Action(1),true)]
	+ SVerticalBox::Slot().AutoHeight()
	[ SNew(SBox).Visibility(HUD->GetWorld()->GetNetMode()==NM_Standalone ? EVisibility::Visible : EVisibility::Collapsed)
	  .Padding(0,6,0,0)[Button(TEXT("PARKOUR TEST   [5]"),EButtonLook::Ghost,Action(5),true)] ]
	+ SVerticalBox::Slot().AutoHeight().Padding(0,6)[Button(TEXT("HOST LAN"),EButtonLook::Ghost,Action(2),true)]
	+ SVerticalBox::Slot().AutoHeight()
	[ Button(TEXT("JOIN LAN"), EButtonLook::Ghost, FSimpleDelegate::CreateLambda([this]() {
		FSlateApplication::Get().SetKeyboardFocus(Address, EFocusCause::SetDirectly);
	}), true, 36) ]
	+ SVerticalBox::Slot().AutoHeight().Padding(16,0,4,14)
	[ SNew(SHorizontalBox)
	  + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(0,0,14,0)
	  [ SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[ SAssignNew(Address,SEditableTextBox).Tag("Address").Style(&EditStyle)
		  .Font(Font(13)).ForegroundColor(White).FocusedForegroundColor(White)
		  .Padding(FMargin(1,5)).SelectAllTextWhenFocused(true).ClearKeyboardFocusOnCommit(true)
		  .Text(FText::FromString(TEXT("127.0.0.1"))).HintText(FText::FromString(TEXT("Host IP")))
		  .OnTextCommitted_Lambda([this](const FText&,ETextCommit::Type How){ if (How==ETextCommit::OnEnter) Choose(3); }) ]
		+ SVerticalBox::Slot().AutoHeight()[Rule()] ]
	  + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Button(TEXT("JOIN"),EButtonLook::Primary,Action(3),false,32)] ]
	+ SVerticalBox::Slot().AutoHeight()[Rule()]
	+ SVerticalBox::Slot().AutoHeight().Padding(0,6,0,0)[Button(TEXT("QUIT"),EButtonLook::Quit,Action(4),true)];
}
TSharedRef<SWidget> SArenaScreen::BuildPause()
{
	auto Action = [this](int32 Id) { return FSimpleDelegate::CreateSP(this,&SArenaScreen::Choose,Id); };
	return SNew(SVerticalBox)
	+ SVerticalBox::Slot().AutoHeight()[Button(TEXT("RESUME"),EButtonLook::Primary,Action(1))]
	+ SVerticalBox::Slot().AutoHeight().Padding(0,8)[Button(TEXT("MAIN MENU"),EButtonLook::Outline,Action(2))]
	+ SVerticalBox::Slot().AutoHeight()[Button(TEXT("QUIT"),EButtonLook::Quit,Action(3))];
}
TSharedRef<SWidget> SArenaScreen::BuildVictory()
{
	return SNew(SHorizontalBox)
	+ SHorizontalBox::Slot().FillWidth(1).Padding(0,0,6,0)[Button(TEXT("PLAY AGAIN"),EButtonLook::Primary,FSimpleDelegate::CreateSP(this,&SArenaScreen::Choose,1))]
	+ SHorizontalBox::Slot().FillWidth(1).Padding(6,0,0,0)[Button(TEXT("MAIN MENU"),EButtonLook::Outline,FSimpleDelegate::CreateSP(this,&SArenaScreen::Choose,2))];
}

int32 SArenaScreen::OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Clip,
	FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
	if (HUD.IsValid())
	{
		if (HUD->GetMenuMode()==ETPSArenaMenuMode::Case) PaintCase(G,Out,Layer);
		else if (HUD->IsMenuVisible()) PaintMenu(G,Out,Layer);
		else PaintCombat(G,Out,Layer);
	}
	return SCompoundWidget::OnPaint(Args,G,Clip,Out,Layer+12,Style,bEnabled);
}
