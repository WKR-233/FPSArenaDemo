#include "SArenaScreen.h"
#include "ArenaUIStyle.h"
#include "FPSArenaHUD.h"
#include "FPSArenaCharacter.h"
#include "EnemyCharacter.h"
#include "FPSArenaGameState.h"
#include "FPSArenaPlayerState.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Text/ShapedTextCache.h"
#include "Fonts/FontCache.h"
#include "Rendering/DrawElementTypes.h"

using namespace ArenaUI;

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
	void Box(FVector2D P,FVector2D Size,FLinearColor Color,bool Rounded=false) const
	{
		if (Size.X<=0 || Size.Y<=0) return;
		static const FSlateRoundedBoxBrush Pill(FLinearColor::White);
		const FSlateBrush* Brush = Rounded ? &Pill : FCoreStyle::Get().GetBrush("WhiteBrush");
		FSlateDrawElement::MakeBox(Out,Layer,Rect(P,Size),Brush,ESlateDrawEffect::None,Color);
	}
	void Bar(FVector2D P,FVector2D Size,float Value,float Trail,FLinearColor Ink) const
	{
		Box(P,Size,White.CopyWithNewOpacity(.2f),true);
		if (Trail>Value) Box(P,{Size.X*Trail,Size.Y},White.CopyWithNewOpacity(.54f),true);
		Box(P,{Size.X*Value,Size.Y},Ink,true);
	}
	// Measure and paint the same shaped run so tracked headings and digits align at every DPI.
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
	void Text(const FString& S,FVector2D P,const FSlateFontInfo& F,FLinearColor Ink,double Align=0,bool Shadow=false) const
	{
		const auto Run = Shape(S,F);
		const FVector2D Size=RunSize(Run);
		P.X -= Size.X * Align;
		if (Shadow)
			FSlateDrawElement::MakeShapedText(Out,Layer,Rect(P+FVector2D(0,1),Size),Run,ESlateDrawEffect::None,Charcoal.CopyWithNewOpacity(.64f*Ink.A),FLinearColor::Transparent);
		FSlateDrawElement::MakeShapedText(Out,Layer+1,Rect(P,Size),Run,ESlateDrawEffect::None,Ink,FLinearColor::Transparent);
	}
	void Line(FVector2D A,FVector2D B,FLinearColor Ink,float Width=1.f) const
	{
		FSlateDrawElement::MakeLines(Out,Layer+2,G.ToPaintGeometry(),TArray<FVector2f>{FVector2f(A),FVector2f(B)},ESlateDrawEffect::None,Ink,true,Width);
	}
	void Gradient(FVector2D P,FVector2D Size,bool Across,float From,float To) const
	{
		FSlateDrawElement::MakeGradient(Out,Layer,Rect(P,Size),
			{FSlateGradientStop(FVector2f::ZeroVector,Charcoal.CopyWithNewOpacity(From)),
			 FSlateGradientStop(FVector2f(Size),Charcoal.CopyWithNewOpacity(To))},
			Across ? Orient_Vertical : Orient_Horizontal);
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
	WaveProgress = 0.f;
	TextCaches.Reset();
}
void SArenaScreen::Tick(const FGeometry& Geometry,double Time,float Delta)
{
	SCompoundWidget::Tick(Geometry,Time,Delta);
	const float Scale = Geometry.GetAccumulatedLayoutTransform().GetScale();
	if (!FMath::IsNearlyEqual(Scale, LastTextScale))
	{
		TextCaches.Reset();
		LastTextScale = Scale;
	}
	if (!HUD.IsValid() || HUD->IsMenuVisible()) return;
	auto* PC = HUD->GetOwningPlayerController();
	if (!PC) return;
	if (auto* Pawn=PC->GetPawn<AFPSArenaCharacter>())
		HealthTrail.Update(Pawn->GetHealth()/FMath::Max(1.f,Pawn->GetMaxHealth()),Delta);
	if (auto* State=PC->GetWorld()->GetGameState<AFPSArenaGameState>())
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
	if (Mode==EFPSArenaMenuMode::Main)
	{
		FSlateDrawElement::MakeGradient(Out,Layer,G.ToPaintGeometry(),
			{{FVector2f(0,0),Charcoal.CopyWithNewOpacity(.84f)},
			 {FVector2f(Size.X*.32f,0),Charcoal.CopyWithNewOpacity(.6f)},
			 {FVector2f(Size.X*.67f,0),Charcoal.CopyWithNewOpacity(.08f)},
			 {FVector2f(Size.X,0),Charcoal.CopyWithNewOpacity(0.f)}},Orient_Vertical);
		P.Text(TEXT("Click to select or press 1-4"),{49,Size.Y-43},Font(10),White.CopyWithNewOpacity(.64f));
		return;
	}
	P.Box({},Size,Charcoal.CopyWithNewOpacity(Mode==EFPSArenaMenuMode::Pause ? .64f : .72f));
	const auto* State=HUD->GetWorld()->GetGameState<AFPSArenaGameState>();
	if (!State) return;
	const auto* Local=HUD->GetOwningPlayerController()->GetPlayerState<AFPSArenaPlayerState>();
	const int32 Kills=State->GetTeamKills(), Goal=State->GetTargetTeamKills();
	const FLinearColor Muted=White.CopyWithNewOpacity(.67f);
	const auto Caption=Font(10,TEXT("Bold"),125);
	if (Mode==EFPSArenaMenuMode::Pause)
	{
		P.Text(TEXT("PAUSED"),C+FVector2D(0,-149),Font(28,TEXT("Bold"),185),White,.5);
		P.Text(FString::Printf(TEXT("WAVE %02d  ·  TEAM %d / %d  ·  KILLS %d"),State->GetWaveNumber(),Kills,Goal,Local?Local->GetKillCount():0),
			C+FVector2D(0,-101),Font(11,TEXT("Regular"),55),Muted,.5);
		P.Box(C+FVector2D(-160,-61),{320,1},White.CopyWithNewOpacity(.2f));
		P.Text(TEXT("MOVE WASD  ·  FIRE LMB  ·  PAUSE ESC  ·  MENU M"),C+FVector2D(0,146),Font(9,TEXT("Regular"),60),Muted,.5);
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
	TArray<const AFPSArenaPlayerState*,TInlineAllocator<2>> Roster;
	for (const auto& PS:State->PlayerArray)
		if (auto* Player=Cast<AFPSArenaPlayerState>(PS)) Roster.Add(Player);
	Roster.Sort([](const AFPSArenaPlayerState& A,const AFPSArenaPlayerState& B){return A.GetPlayerId()<B.GetPlayerId();});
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
	const auto* State=PC->GetWorld()->GetGameState<AFPSArenaGameState>();
	const auto* Pawn=PC->GetPawn<AFPSArenaCharacter>();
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
	if (State)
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
			const auto* Ally=PS->GetPawn<AFPSArenaCharacter>();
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

	TArray<FBox2D,TInlineAllocator<8>> Labels;
	for (const auto& Entry:EnemyTrails)
	{
		auto* Enemy=Entry.Key.Get();
		FVector2D ViewportPixel;
		if (!Enemy || !PC->ProjectWorldLocationToScreen(Enemy->GetHealthCaptionLocation(), ViewportPixel, false)) continue;
		// ScreenToWidgetLocal uses the viewport's desktop-space tick geometry.
		// Match that space so moving the window cannot offset the marker.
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
	const float Gap=5+5*Fade(Now-HUD->FireTime,.16f);
	for (const FVector2D Dir:{FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1)})
	{
		P.Line(C+Dir*Gap,C+Dir*(Gap+5),Charcoal.CopyWithNewOpacity(.65f),2.5f);
		P.Line(C+Dir*Gap,C+Dir*(Gap+5),White,1.15f);
	}
	P.Box(C-FVector2D(1,1),{2,2},White,true);
	const float Hit=Fade(Now-HUD->HitTime,.16f);
	if (Hit>0)
		for (const FVector2D Dir:{FVector2D(1,1),FVector2D(-1,1),FVector2D(1,-1),FVector2D(-1,-1)})
			P.Line(C+Dir*8,C+Dir*13,Red.CopyWithNewOpacity(Hit),1.8f);
	const float Kill=Fade(Now-HUD->KillTime,1.f);
	if (Kill>0) P.Text(TEXT("+1 KILL"),C+FVector2D(0,26+Kill*15),Small,White.CopyWithNewOpacity(FMath::Min(1.f,Kill*3)),.5,true);
}
