#include "Engine/Texture2D.h"
#include "SArenaScreen.h"
#include "Algo/Compare.h"
#include "ArenaUIStyle.h"
#include "TPSArenaHUD.h"
#include "TPSArenaCharacter.h"
#include "EnemyCharacter.h"
#include "TPSArenaGameState.h"
#include "TPSArenaPlayerState.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Text/ShapedTextCache.h"
#include "Fonts/FontCache.h"
#include "Rendering/DrawElementTypes.h"

using namespace ArenaUI;
using namespace ArenaCase;

namespace
{
struct FPainter
{
	const FGeometry& G;
	FSlateWindowElementList& Out;
	int32 Layer;
	TMap<FString, TSharedPtr<FShapedTextCache>>& TextCaches;
	FPaintGeometry Rect(FVector2D P,FVector2D Size) const
	{
		return G.ToPaintGeometry(FVector2f(Size),FSlateLayoutTransform(FVector2f(P)));
	}
	void Box(FVector2D P,FVector2D Size,FLinearColor Color,bool bRounded=false) const
	{
		if (Size.X<=0 || Size.Y<=0) return;
		static const FSlateRoundedBoxBrush Pill(FLinearColor::White);
		const FSlateBrush* Brush = bRounded ? &Pill : FCoreStyle::Get().GetBrush("WhiteBrush");
		FSlateDrawElement::MakeBox(Out,Layer,Rect(P,Size),Brush,ESlateDrawEffect::None,Color);
	}
	void Bar(FVector2D P,FVector2D Size,float Value,float Trail,FLinearColor Ink) const
	{
		Box(P,Size,White.CopyWithNewOpacity(.2f),true);
		if (Trail>Value) Box(P,{Size.X*Trail,Size.Y},White.CopyWithNewOpacity(.54f),true);
		Box(P,{Size.X*Value,Size.Y},Ink,true);
	}
	// 测量和绘制共用排版结果，避免 DPI 缩放后文字错位。
	FShapedGlyphSequenceRef Shape(const FString& S,const FSlateFontInfo& F) const
	{
		auto& Cache = TextCaches.FindOrAdd(S);
		if (!Cache)
			Cache = FShapedTextCache::Create(FSlateApplication::Get().GetRenderer()->GetFontCache());
		const auto Direction = TextBiDi::ETextDirection::LeftToRight;
		const FCachedShapedTextKey Key(FTextRange(0,S.Len()), G.GetAccumulatedLayoutTransform().GetScale(),
			FShapedTextContext(ETextShapingMethod::KerningOnly, Direction), F);
		return Cache->FindOrAddShapedText(Key,*S,Direction);
	}
	FVector2D RunSize(const FShapedGlyphSequenceRef& Run) const
	{
		return FVector2D(Run->GetMeasuredWidth(),Run->GetMaxTextHeight()) / G.GetAccumulatedLayoutTransform().GetScale();
	}
	FVector2D Measure(const FString& S,const FSlateFontInfo& F) const { return RunSize(Shape(S,F)); }
	void Text(const FString& S,FVector2D P,const FSlateFontInfo& F,FLinearColor Ink,double Align=0,bool bShadow=false) const
	{
		const auto Run = Shape(S,F);
		const FVector2D Size=RunSize(Run);
		P.X -= Size.X * Align;
		if (bShadow)
			FSlateDrawElement::MakeShapedText(Out,Layer,Rect(P+FVector2D(0,1),Size),Run,ESlateDrawEffect::None,Charcoal.CopyWithNewOpacity(.64f*Ink.A),FLinearColor::Transparent);
		FSlateDrawElement::MakeShapedText(Out,Layer+1,Rect(P,Size),Run,ESlateDrawEffect::None,Ink,FLinearColor::Transparent);
	}
	void Line(FVector2D A,FVector2D B,FLinearColor Ink,float Width=1.f) const
	{
		FSlateDrawElement::MakeLines(Out,Layer+2,G.ToPaintGeometry(),TArray<FVector2f>{FVector2f(A),FVector2f(B)},ESlateDrawEffect::None,Ink,true,Width);
	}
	void Gradient(FVector2D P,FVector2D Size,bool bHorizontal,float From,float To) const
	{
		FSlateDrawElement::MakeGradient(Out,Layer,Rect(P,Size),
			{FSlateGradientStop(FVector2f::ZeroVector,Charcoal.CopyWithNewOpacity(From)),
			 FSlateGradientStop(FVector2f(Size),Charcoal.CopyWithNewOpacity(To))},
			bHorizontal ? Orient_Vertical : Orient_Horizontal);
	}
};
FString Number(int32 N) { return FString::FromInt(N); }
float Fade(double Age,float Duration) { return FMath::Clamp(1.f-float(Age)/Duration,0.f,1.f); }
}

void SArenaScreen::FHealthTrail::Update(float Ratio,float Delta)
{
	if (Ratio != Target)
	{
		Start = Ratio > Target ? Ratio : Value;
		Target = Ratio;
		Elapsed = 0;
	}
	Elapsed += Delta;
	Value = FMath::Lerp(Start,Target,FMath::SmoothStep(0.f,.56f,Elapsed));
}
void SArenaScreen::ResetTrails()
{
	HealthTrail = {};
	EnemyTrails.Reset();
	NextLootScan = 0;
	ClosestLoot.Reset();
	WaveProgress = 0.f;
	AimFocus = 0.f;
	TextCaches.Reset();
}
void SArenaScreen::Tick(const FGeometry& Geometry,double Time,float Delta)
{
	SCompoundWidget::Tick(Geometry,Time,Delta);
	if (!HUD.IsValid() || HUD->GetMenuMode()!=ETPSArenaMenuMode::Case)
	{
		DraggedItemIndex=INDEX_NONE;
		CursorCell={-1,-1};
	}
	else if (auto* Owner=HUD->GetOwningPlayerController())
	{
		if (auto* Pawn=Owner->GetPawn<ATPSArenaCharacter>()) SyncAmmo(*Pawn);
	}
	const float Scale = Geometry.GetAccumulatedLayoutTransform().GetScale();
	if (!FMath::IsNearlyEqual(Scale, LastTextScale))
	{
		TextCaches.Reset();
		LastTextScale = Scale;
	}
	if (!HUD.IsValid() || HUD->IsMenuVisible()) return;
	auto* PC = HUD->GetOwningPlayerController();
	if (!PC) return;
	bool bOnTarget = false;
	if (auto* Pawn=PC->GetPawn<ATPSArenaCharacter>())
	{
		if (Time >= NextLootScan)
		{
			NextLootScan = Time + .1;
			const auto Loot = Pawn->NearbyLoot();
			LootCount = Loot.Num();
			ClosestLoot = LootCount ? Loot[0] : nullptr;
		}
		HealthTrail.Update(Pawn->GetHealth()/FMath::Max(1.f,Pawn->GetMaxHealth()),Delta);
		FVector Eye;
		FRotator View;
		PC->GetPlayerViewPoint(Eye,View);
		FHitResult Hit;
		if (Pawn->IsAlive() && PC->GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+View.Vector()*Pawn->GetFireRange(),
			ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(ArenaAimFocus),true,Pawn)))
		{
			const auto* Enemy = Cast<AEnemyCharacter>(Hit.GetActor());
			bOnTarget = Enemy && Enemy->IsAlive();
		}
	}
	AimFocus = FMath::Lerp(AimFocus,bOnTarget ? 1.f : 0.f,1.f-FMath::Exp(-Delta*(bOnTarget ? 23.f : 14.f)));
	if (auto* State=PC->GetWorld()->GetGameState<ATPSArenaGameState>())
		WaveProgress=FMath::FInterpTo(WaveProgress,float(State->GetTeamKills())/FMath::Max(1,State->GetTargetTeamKills()),Delta,10.f);
	for (auto It=EnemyTrails.CreateIterator();It;++It)
		if (!It.Key().IsValid() || !It.Key()->IsAlive()) It.RemoveCurrent();
	for (TActorIterator<AEnemyCharacter> It(PC->GetWorld());It;++It)
		if (It->IsAlive()) EnemyTrails.FindOrAdd(*It).Update(It->GetHealthRatio(),Delta);
}

void SArenaScreen::PaintMenu(const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const
{
	FPainter P{G,Out,Layer,TextCaches};
	const FVector2D Size=G.GetLocalSize(), C=Size*.5;
	const auto Mode=HUD->GetMenuMode();
	if (Mode==ETPSArenaMenuMode::Main)
	{
		const FLinearColor Shade(FColor(12,16,20));
		FSlateDrawElement::MakeGradient(Out,Layer,G.ToPaintGeometry(),
			{{FVector2f(0,0),Shade.CopyWithNewOpacity(.84f)},
			 {FVector2f(Size.X*.32f,0),Shade.CopyWithNewOpacity(.6f)},
			 {FVector2f(Size.X*.67f,0),Shade.CopyWithNewOpacity(.08f)},
			 {FVector2f(Size.X,0),Shade.CopyWithNewOpacity(0.f)}},Orient_Vertical);
		P.Text(HUD->GetWorld()->GetNetMode()==NM_Standalone ? TEXT("Click to select or press 1-5") : TEXT("Click to select or press 1-4"),{49,Size.Y-43},Font(10),White.CopyWithNewOpacity(.64f));
		return;
	}
	P.Box({},Size,Charcoal.CopyWithNewOpacity(Mode==ETPSArenaMenuMode::Pause ? .64f : .72f));
	const auto* State=HUD->GetWorld()->GetGameState<ATPSArenaGameState>();
	if (!State) return;
	const auto* Local=HUD->GetOwningPlayerController()->GetPlayerState<ATPSArenaPlayerState>();
	const int32 Kills=State->GetTeamKills(), Goal=State->GetTargetTeamKills();
	const FLinearColor Muted=White.CopyWithNewOpacity(.67f);
	const auto Caption=Font(10,TEXT("Bold"),125);
	if (Mode==ETPSArenaMenuMode::Pause)
	{
		P.Text(TEXT("PAUSED"),C+FVector2D(0,-149),Font(28,TEXT("Bold"),185),White,.5);
		P.Text(State->bParkourTest ? FString(TEXT("PARKOUR TEST")) : FString::Printf(TEXT("WAVE %02d  ·  TEAM %d / %d  ·  KILLS %d"),State->GetWaveNumber(),Kills,Goal,Local?Local->GetKillCount():0),
			C+FVector2D(0,-101),Font(11,TEXT("Regular"),55),Muted,.5);
		P.Box(C+FVector2D(-160,-61),{320,1},White.CopyWithNewOpacity(.2f));
		P.Text(TEXT("WASD 移动    左键 射击    右键 瞄准    R 换弹    B 背包    ESC 暂停    M 菜单"),C+FVector2D(0,146),Font(9,TEXT("Regular"),60),Muted,.5);
		return;
	}
	const double Left=C.X-230, Right=C.X+230;
	P.Text(FString::Printf(TEXT("WAVE %02d CLEARED"),State->GetWaveNumber()),{C.X,C.Y-166},Caption,Muted,.5);
	P.Text(TEXT("VICTORY"),{C.X,C.Y-140},Font(34,TEXT("Bold"),195),White,.5);
	double Y=C.Y-76;
	auto Rule=[&](){P.Box({Left,Y},{460,1},White.CopyWithNewOpacity(.18f));};
	auto Row=[&](FString Name,FString K,FString D,FString Share,const FSlateFontInfo& F,FLinearColor Color)
	{
		P.Text(Name,{Left,Y},F,Color);
		P.Text(K,{Left+246,Y},F,Color,.5);
		P.Text(D,{Left+329,Y},F,Color,.5);
		P.Text(Share,{Right,Y},F,Color,1);
	};
	Rule(); Y+=12;
	Row(TEXT("PLAYER"),TEXT("KILLS"),TEXT("DEATHS"),TEXT("SHARE"),Caption,Muted);
	Y+=26; Rule(); Y+=9;
	int32 Index=0,TotalDeaths=0;
	TArray<const ATPSArenaPlayerState*,TInlineAllocator<2>> Roster;
	for (const auto& PS:State->PlayerArray)
		if (auto* Player=Cast<ATPSArenaPlayerState>(PS)) Roster.Add(Player);
	Roster.Sort([](const ATPSArenaPlayerState& A,const ATPSArenaPlayerState& B){return A.GetPlayerId()<B.GetPlayerId();});
	for (const auto* Player:Roster)
	{
		++Index;
		TotalDeaths+=Player->GetDeathCount();
		Row(FString::Printf(TEXT("Player %d  (%s)"),Index,Player==Local?TEXT("You"):TEXT("Ally")),
			Number(Player->GetKillCount()),Number(Player->GetDeathCount()),
			FString::Printf(TEXT("%d%%"),Kills ? FMath::RoundToInt(100.f*Player->GetKillCount()/Kills) : 0),Font(13),White);
		Y+=30;
	}
	Rule(); Y+=11;
	Row(TEXT("TEAM TOTAL"),FString::Printf(TEXT("%d / %d"),Kills,Goal),Number(TotalDeaths),TEXT("100%"),Caption,White);
}

void SArenaScreen::PaintCombat(const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const
{
	auto* PC=HUD->GetOwningPlayerController();
	if (!PC) return;
	const auto* State=PC->GetWorld()->GetGameState<ATPSArenaGameState>();
	const auto* Pawn=PC->GetPawn<ATPSArenaCharacter>();
	const FVector2D Size=G.GetLocalSize(), C=Size*.5;
	FPainter P{G,Out,Layer,TextCaches};
	P.Gradient({}, {Size.X,96},false,.42f,0.f);
	P.Gradient({0,Size.Y-125},{Size.X,125},false,0.f,.42f);
	double Now=FPlatformTime::Seconds();
	float Damage=Fade(Now-HUD->DamageTime,.43f);
	if (Damage>0)
		FSlateDrawElement::MakeBox(Out,Layer+1,G.ToPaintGeometry(),&VignetteBrush,ESlateDrawEffect::None,Red.CopyWithNewOpacity(Damage*.58f));
	P.Layer+=2;
	const auto Small=Font(10,TEXT("Bold"),105);
	const auto Numeric=Font(14,TEXT("Bold"));
	const FLinearColor Soft=White.CopyWithNewOpacity(.68f);
	if (State && State->bParkourTest)
		P.Text(TEXT("PARKOUR TEST    [M] 菜单"),{C.X,24},Small,White,.5,true);
	else if (State)
	{
		const FString Wave=FString::Printf(TEXT("WAVE %02d"),State->GetWaveNumber());
		const FString Kills=Number(State->GetTeamKills());
		const FString End=FString::Printf(TEXT(" / %d"),State->GetTargetTeamKills());
		const FString Left=FString::Printf(TEXT("%d LEFT"),EnemyTrails.Num());
		const double A=P.Measure(Wave,Small).X, B=P.Measure(TEXT("KILLS"),Small).X;
		const double K=P.Measure(Kills,Numeric).X, E=P.Measure(End,Small).X;
		double X=C.X-(A+B+K+E+P.Measure(Left,Small).X+62)*.5;
		P.Text(Wave,{X,24},Small,White,0,true); X+=A+13;
		P.Box({X,27},{1,11},White.CopyWithNewOpacity(.28f)); X+=14;
		P.Text(TEXT("KILLS"),{X,24},Small,Soft,0,true); X+=B+8;
		P.Text(Kills,{X,20},Numeric,White,0,true); X+=K;
		P.Text(End,{X,24},Small,Soft,0,true); X+=E+13;
		P.Box({X,27},{1,11},White.CopyWithNewOpacity(.28f)); X+=14;
		P.Text(Left,{X,24},Small,White,0,true);
		P.Bar({C.X-88,49},{176,2},WaveProgress,0,White);
	}
	const float HP=Pawn? Pawn->GetHealth():0;
	const float Ratio=Pawn? HP/FMath::Max(1.f,Pawn->GetMaxHealth()):0;
	const FLinearColor Life=Ratio<=.35f?Red:White;
	const double Bottom=Size.Y-30;
	if (State)
	{
		for (const auto& PS:State->PlayerArray)
		{
			if (!PS || PS==PC->PlayerState) continue;
			const auto* Ally=PS->GetPawn<ATPSArenaCharacter>();
			float AllyHP=Ally?Ally->GetHealth():0;
			P.Text(TEXT("ALLY"),{32,Bottom-78},Small,Soft,0,true);
			P.Bar({83,Bottom-70},{80,3},Ally ? AllyHP/FMath::Max(1.f,Ally->GetMaxHealth()):0,0,White);
			P.Text(Number(FMath::CeilToInt(AllyHP)),{174,Bottom-79},Font(11),White,0,true);
			break;
		}
	}
	P.Text(Number(FMath::CeilToInt(HP)),{32,Bottom-58},Font(39,TEXT("Light")),Life,0,true);
	const double BarX=132;
	P.Text(TEXT("HEALTH"),{BarX,Bottom-34},Small,Soft,0,true);
	if (Ratio<=.35f) P.Text(TEXT("LOW HEALTH"),{BarX+176,Bottom-34},Font(9,TEXT("Bold"),75),Red,1,true);
	P.Bar({BarX,Bottom-12},{176,5},Ratio,HealthTrail.Value,Life);

	if (Pawn)
	{
		P.Text(FString::Printf(TEXT("[%d]  %s"),Pawn->EquippedItem()+1,Pawn->Gun().Name),{Size.X-32,Bottom-62},Small,Soft,1,true);
		if (auto* Drop = ClosestLoot.Get())
		{
			const auto& Gun = Guns[Drop->AmmoType];
			const FString Item = Drop->bKit ? FString(TEXT("MED KIT +1")) : FString::Printf(TEXT("%s AMMO +%d"),Gun.AmmoName,Gun.Capacity);
			FString Prompt;
			if (Pawn->GetDistanceTo(Drop) <= ATPSArenaCharacter::PickupRange)
			{
				const bool bCaseFull = !Drop->bKit && !Pawn->CanTakeAmmo(Drop->AmmoType);
				Prompt = (bCaseFull ? TEXT("CASE FULL  ") : TEXT("[E] 拾取 ")) + Item + TEXT("      ");
			}
			P.Text(Prompt+FString::Printf(TEXT("长按 [E] 全部拾取 (%d)"),LootCount),{C.X,Size.Y-100},Small,White,.5,true);
		}
		P.Text(FString::Printf(TEXT("%02d / %03d"),Pawn->Loaded(),Pawn->Spare()),{Size.X-32,Bottom-43},Font(23),Pawn->Loaded()?White:Red,1,true);
		if (Pawn->IsReloading() || Pawn->Loaded() < Pawn->Gun().Capacity)
		{
			const TCHAR* Hint = Pawn->Spare() ? TEXT("[R] 换弹") : TEXT("NO RESERVE");
			if (Pawn->IsReloading()) Hint = TEXT("RELOADING");
			P.Text(Hint, {Size.X - 190, Bottom - 32}, Small, Soft, 1, true);
		}
	}

	TArray<FBox2D,TInlineAllocator<8>> Labels;
	for (const auto& Entry:EnemyTrails)
	{
		auto* Enemy=Entry.Key.Get();
		FVector2D ViewportPixel;
		if (!Enemy || !PC->ProjectWorldLocationToScreen(Enemy->GetHealthCaptionLocation(), ViewportPixel, false)) continue;
		// ScreenToWidgetLocal 使用桌面坐标。
		// 这里要传入 Tick 时的布局，避免拖动窗口后标记偏移。
		FVector2D Point;
		USlateBlueprintLibrary::ScreenToWidgetLocal(PC, GetTickSpaceGeometry(), ViewportPixel, Point);
		if (Point.X<0 || Point.X>Size.X || Point.Y<0 || Point.Y>Size.Y) continue;
		FBox2D Label(Point-FVector2D(48,18),Point+FVector2D(48,4));
		while (Labels.ContainsByPredicate([&](const FBox2D& Other){return Other.Intersect(Label);}))
			Label=Label.ShiftBy({0,-25});
		Labels.Add(Label);
		Point.Y=Label.Max.Y-4;
		const FString Caption=FString::Printf(TEXT("%s %d"),*Enemy->GetTacticLabel(),FMath::CeilToInt(Enemy->GetHealth()));
		const auto F=Font(10,TEXT("Bold"),35);
		P.Text(Caption,Point-FVector2D(0,19),F,White,.5,true);
		if (Enemy->GetTacticLabel()==TEXT("FOCUS"))
			P.Box(Point-FVector2D(P.Measure(Caption,F).X*.5+10,13),{5,5},Red,true);
		P.Bar(Point-FVector2D(36,0),{72,3.5},Enemy->GetHealthRatio(),Entry.Value.Value,Enemy->GetHealthRatio()<=.35f?Red:White);
	}
	const float Aim=Pawn ? Pawn->GetAimAlpha() : 0.f;
	const float Gap=FMath::Lerp(FMath::Lerp(6.f,2.5f,AimFocus),FMath::Lerp(3.f,1.6f,AimFocus),Aim)
		+ FMath::Lerp(5.f,3.f,Aim)*Fade(Now-HUD->FireTime,.16f);
	for (const FVector2D Dir:{FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1)})
	{
		P.Line(C+Dir*Gap,C+Dir*(Gap+5),Charcoal.CopyWithNewOpacity(.65f),2.5f);
		P.Line(C+Dir*Gap,C+Dir*(Gap+5),White,1.15f);
	}
	P.Box(C-FVector2D(1,1),{2,2},White,true);
	const float Hit=Fade(Now-HUD->HitTime,.24f);
	if (Hit>0)
		for (const FVector2D Dir:{FVector2D(1,1),FVector2D(-1,1),FVector2D(1,-1),FVector2D(-1,-1)})
		{
			P.Line(C+Dir*7,C+Dir*16,Charcoal.CopyWithNewOpacity(Hit),4.5f);
			P.Line(C+Dir*7,C+Dir*16,Red.CopyWithNewOpacity(Hit),2.8f);
		}
	const float Kill=Fade(Now-HUD->KillTime,1.f);
	if (Kill>0) P.Text(TEXT("+1 KILL"),C+FVector2D(0,26+Kill*15),Small,White.CopyWithNewOpacity(FMath::Min(1.f,Kill*3)),.5,true);
}

namespace
{
constexpr int32 CaseCell = 60;
FVector2D CaseOrigin(const FGeometry& G) { return (G.GetLocalSize()-FVector2D(CaseSize)*CaseCell)*.5; }
}

void SArenaScreen::InitCase()
{
	for (const auto& Spec : Guns) Items.Add(FItem{Spec.Name,Spec.Pos,Spec.Size,Spec.bRotated});
	Items.Add(FItem{TEXT("MED KIT   /   +40 HP"),{11,3},KitSize});
	for (const auto& Texture : HUD->CaseIcons)
	{
		auto& Icon = Icons.AddDefaulted_GetRef();
		Icon.SetResourceObject(Texture.Get());
		Icon.DrawAs = ESlateBrushDrawType::Image;
	}
	// 本地只保存布局，物品数量和装备状态以服务器为准。
	TArray<FString> Rows;
	GConfig->GetArray(TEXT("Arena.Case"),TEXT("Layout"),Rows,GGameUserSettingsIni);
	if (Rows.Num()<Items.Num() || Rows.Num()>CaseSize.X*CaseSize.Y) return;
	const auto Defaults=Items;
	for (int32 I=0;I<Rows.Num();++I)
	{
		const int32 Code=FCString::Atoi(*Rows[I]);
		if (I>=Defaults.Num())
		{
			const int32 Slot=Code/100000-1;
			if (Slot<0 || Slot>=GunCount) { Items=Defaults; return; }
			Items.Add(FItem{Guns[Slot].Name,{0,0},{1,1},false,Slot});
		}
		Items[I].Pos={Code%100,(Code/100)%100};
		Items[I].bRotated=Code%100000>=10000;
	}
	for (int32 I=0;I<Items.Num();++I)
		if (!Fits(I,Items[I])) { Items=Defaults; break; }
}

void SArenaScreen::SaveCase() const
{
	TArray<FString> Rows;
	for (const auto& Item:Items)
		Rows.Add(FString::FromInt(Item.Pos.X+100*Item.Pos.Y+(Item.bRotated?10000:0)+(Item.Ammo+1)*100000));
	GConfig->SetArray(TEXT("Arena.Case"),TEXT("Layout"),Rows,GGameUserSettingsIni);
	GConfig->Flush(false,GGameUserSettingsIni);
}

void SArenaScreen::SyncAmmo(const ATPSArenaCharacter& Pawn)
{
	int32 Remaining[GunCount];
	for (int32 Slot = 0; Slot < GunCount; ++Slot)
	{
		Remaining[Slot] = Pawn.Spare(Slot);
	}
	if (Algo::Compare(LastAmmo, Remaining)) return;
	LastAmmo.Reset(GunCount);
	LastAmmo.Append(Remaining, GunCount);

	auto FillStack = [&](FItem& Stack)
	{
		int32& Rounds = Remaining[Stack.Ammo];
		Stack.Count = FMath::Min(Rounds, Guns[Stack.Ammo].StackLimit());
		Rounds -= Stack.Count;
	};
	// 优先补满已有弹堆，避免换弹后背包重新排位。
	for (auto& Item : Items)
	{
		if (Item.Ammo != INDEX_NONE) FillStack(Item);
	}
	if (Items.RemoveAll([](const FItem& Item) { return Item.Ammo != INDEX_NONE && Item.Count == 0; }))
	{
		DraggedItemIndex = INDEX_NONE;
	}

	int32 Cell = 0;
	for (int32 Slot = 0; Slot < GunCount; ++Slot)
	{
		while (Remaining[Slot] > 0 && Cell < CaseSize.X * CaseSize.Y)
		{
			const FIntPoint Position(Cell % CaseSize.X, Cell / CaseSize.X);
			++Cell;
			FItem Stack{Guns[Slot].Name, Position, {1, 1}, false, Slot};
			if (!Fits(INDEX_NONE, Stack)) continue;
			FillStack(Stack);
			Items.Add(Stack);
		}
	}
}

int32 SArenaScreen::UnderCursor() const
{
	return Items.IndexOfByPredicate([this](const FItem& Item) {
		return FIntRect(Item.Pos,Item.Pos+Item.Extent()).Contains(CursorCell);
	});
}

bool SArenaScreen::Fits(int32 Id,const FItem& Candidate) const
{
	const FIntRect Area(Candidate.Pos,Candidate.Pos+Candidate.Extent());
	if (Area.Min.X<0 || Area.Min.Y<0 || Area.Max.X>CaseSize.X || Area.Max.Y>CaseSize.Y) return false;
	for (int32 I=0;I<Items.Num();++I)
		if (I!=Id && Area.Intersect(FIntRect(Items[I].Pos,Items[I].Pos+Items[I].Extent()))) return false;
	return true;
}

SArenaScreen::FItem SArenaScreen::Preview() const
{
	FItem Item=Items[DraggedItemIndex];
	Item.Pos=CursorCell-GrabCell;
	Item.bRotated=bDragRotated;
	return Item;
}

void SArenaScreen::RotateItem()
{
	if (DraggedItemIndex != INDEX_NONE)
	{
		Swap(GrabCell.X, GrabCell.Y);
		bDragRotated = !bDragRotated;
		return;
	}

	const int32 Index = UnderCursor();
	if (Index == INDEX_NONE) return;

	FItem Item = Items[Index];
	Item.bRotated = !Item.bRotated;
	if (!Fits(Index, Item)) return;

	Items[Index] = Item;
	SaveCase();
}

FReply SArenaScreen::OnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
	if (!HUD.IsValid() || HUD->GetMenuMode()!=ETPSArenaMenuMode::Case) return FReply::Unhandled();
	const FVector2D P=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-CaseOrigin(G))/CaseCell;
	CursorCell={FMath::FloorToInt32(P.X),FMath::FloorToInt32(P.Y)};
	return FReply::Handled();
}

FReply SArenaScreen::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
	if (!OnMouseMove(G,E).IsEventHandled()) return FReply::Unhandled();
	if (E.GetEffectingButton()==EKeys::RightMouseButton) RotateItem();
	if (E.GetEffectingButton()==EKeys::LeftMouseButton)
	{
		DraggedItemIndex=UnderCursor();
		if (DraggedItemIndex!=INDEX_NONE)
		{
			GrabCell=CursorCell-Items[DraggedItemIndex].Pos;
			bDragRotated=Items[DraggedItemIndex].bRotated;
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}
	}
	return FReply::Handled();
}

FReply SArenaScreen::OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
	const bool bCaseOpen=OnMouseMove(G,E).IsEventHandled();
	if (E.GetEffectingButton()==EKeys::LeftMouseButton && DraggedItemIndex!=INDEX_NONE)
	{
		const FItem Candidate = Preview();
		if (bCaseOpen && Fits(DraggedItemIndex, Candidate))
		{
			Items[DraggedItemIndex] = Candidate;
			SaveCase();
		}
		DraggedItemIndex=INDEX_NONE;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return bCaseOpen ? FReply::Handled() : FReply::Unhandled();
}

FReply SArenaScreen::OnMouseButtonDoubleClick(const FGeometry& G,const FPointerEvent& E)
{
	if (!OnMouseMove(G,E).IsEventHandled()) return FReply::Unhandled();
	const int32 I=UnderCursor();
	if (I!=INDEX_NONE && Items[I].Ammo==INDEX_NONE && E.GetEffectingButton()==EKeys::LeftMouseButton)
		if (auto* Pawn=HUD->GetOwningPlayerController()->GetPawn<ATPSArenaCharacter>()) Pawn->ServerUseItem(I);
	return FReply::Handled();
}

void SArenaScreen::PaintCase(const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const
{
	FPainter P{G,Out,Layer,TextCaches};
	const auto* Pawn=HUD->GetOwningPlayerController()->GetPawn<ATPSArenaCharacter>();
	const FVector2D O=CaseOrigin(G), Size=FVector2D(CaseSize)*CaseCell;
	const FLinearColor Ink(FColor(0,0,0)), Rim(FColor(135,135,135)), Mint(FColor::White);
	const auto Small=Font(10,TEXT("Bold"),92);
	P.Box({},G.GetLocalSize(),Ink.CopyWithNewOpacity(.84f));
	P.Box(O-FVector2D(21,21),Size+FVector2D(42,42),Rim);
	P.Box(O-FVector2D(20,20),Size+FVector2D(40,40),Ink);
	P.Box(O-FVector2D(10,10),Size+FVector2D(20,20),FLinearColor::Black);
	P.Box(O,Size,FLinearColor(FColor(36,36,36)));

	P.Text(TEXT("FIELD CASE"),O-FVector2D(20,65),Font(19,TEXT("Bold"),180),White);
	int32 Used=0; for (const auto& Item:Items) Used+=Item.Size.X*Item.Size.Y;
	P.Text(FString::Printf(TEXT("%d  ×  %d     /     %d  OF  %d"),CaseSize.X,CaseSize.Y,Used,CaseSize.X*CaseSize.Y),O+FVector2D(Size.X+20,-56),Small,Mint,1);
	for (int32 X=0;X<=CaseSize.X;++X) P.Line(O+FVector2D(X*CaseCell,0),O+FVector2D(X*CaseCell,Size.Y),Rim);
	for (int32 Y=0;Y<=CaseSize.Y;++Y) P.Line(O+FVector2D(0,Y*CaseCell),O+FVector2D(Size.X,Y*CaseCell),Rim);
	const int32 Hover=DraggedItemIndex==INDEX_NONE ? UnderCursor() : DraggedItemIndex;
	auto Draw=[&](int32 I,FItem Item,bool bDragging)
	{
		const FVector2D Pos=O+FVector2D(Item.Pos)*CaseCell, D=FVector2D(Item.Extent())*CaseCell;
		const bool bEquipped=Pawn && Pawn->EquippedItem()==I;
		const bool bHovered = Hover == I;
		FLinearColor Tint = bHovered ? White : Ink;
		float Opacity = bHovered ? .2f : .74f;
		if (bDragging)
		{
			Tint = Fits(I, Item) ? Mint : Red;
			Opacity = .46f;
		}
		P.Box(Pos + FVector2D(1, 1), D - FVector2D(2, 2), Tint.CopyWithNewOpacity(Opacity));
		if (Item.Ammo!=INDEX_NONE)
		{
			const FLinearColor Accent=Pawn && Pawn->EquippedItem()==Item.Ammo ? Mint : FLinearColor(FColor(185,185,185));
			P.Box(Pos+FVector2D(6,6),{48,18},Accent);
			P.Text(Guns[Item.Ammo].AmmoName,Pos+FVector2D(30,7),Font(9,TEXT("Bold")),Ink,.5);
			for (int32 J=0;J<3;++J) P.Box(Pos+FVector2D(7+5*J,33),{3,15},Accent,true);
			P.Text(Number(Item.Count),Pos+FVector2D(54,31),Font(11,TEXT("Bold")),White,1,true);
			return;
		}
		const FVector2D DrawSize=FVector2D(Item.Size)*CaseCell-FVector2D(10,10);
		const FVector2D Origin=Pos+(D-DrawSize)*.5;
		for (int32 Pass=0;Pass<2;++Pass)
			FSlateDrawElement::MakeRotatedBox(Out,P.Layer+1+Pass,P.Rect(Origin+FVector2D(0,Pass?0:4),DrawSize),&Icons[I],
				ESlateDrawEffect::None,Item.bRotated?HALF_PI:0.f,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,
				Pass?White:FLinearColor(0,0,0,.65));
		P.Layer+=3;
		if (I<GunCount) P.Text(FString::Printf(TEXT("[%d]%s"),I+1,bEquipped?TEXT(" EQUIPPED"):TEXT("")),Pos+FVector2D(8,5),Font(8,TEXT("Bold"),65),bEquipped?Mint:White,0,true);
		if (Pawn && I==GunCount) P.Text(FString::Printf(TEXT("%d / %d"),Pawn->KitCount(),KitLimit),Pos+D-FVector2D(7,21),Small,White,1,true);
	};
	P.Layer+=3;
	for (int32 I=0;I<Items.Num();++I) if (I!=DraggedItemIndex) Draw(I,Items[I],false);
	if (DraggedItemIndex!=INDEX_NONE) Draw(DraggedItemIndex,Preview(),true);
	FString Label=Hover!=INDEX_NONE ? Items[Hover].Name : TEXT("选择物品");
	if (Hover!=INDEX_NONE && Items[Hover].Ammo!=INDEX_NONE)
		Label+=FString::Printf(TEXT("  AMMO  %d/%d"),Items[Hover].Count,Guns[Items[Hover].Ammo].StackLimit());
	P.Text(Label,O+FVector2D(-19,Size.Y+37),Small,Mint);
	P.Text(TEXT("拖动 移动    R 旋转    双击 装备或使用    B 关闭"),
		O+FVector2D(Size.X+19,Size.Y+37),Font(10,TEXT("Regular"),32),White,1);
}
