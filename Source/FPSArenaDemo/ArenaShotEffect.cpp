#include "ArenaShotEffect.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AArenaShotEffect::AArenaShotEffect()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
	InitialLifeSpan = 0.075f;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Pulse(TEXT("/Game/Art/VFX/SM_bullet_foam_tip"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Emission(TEXT("/Game/Art/VFX/M_Pulse"));
	PulseMesh = Pulse.Object;
	Glow = Emission.Object;
}

void AArenaShotEffect::Streak(const FVector& Start, const FVector& End, float Width)
{
	const FVector Delta = End - Start;
	if (Delta.IsNearlyZero()) return;
	UStaticMeshComponent* Segment = NewObject<UStaticMeshComponent>(this);
	Segment->SetStaticMesh(PulseMesh);
	Segment->SetMaterial(0, Glow);
	Segment->SetCastShadow(false);
	Segment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Segment->SetCanEverAffectNavigation(false);
	Segment->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Delta).ToQuat(), Start,
		FVector(Width, Width, Delta.Size() / 6.f)));
	Segment->RegisterComponent();
}

void AArenaShotEffect::ShowShot(const FVector& Muzzle, const FVector& End, bool bHit, const FVector& Normal)
{
	const FVector Direction = (End - Muzzle).GetSafeNormal();
	Streak(Muzzle, Muzzle + Direction * 14.f, 2.8f);
	Streak(Muzzle, End, 0.72f);
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(RootComponent);
	Light->SetIntensity(75.f);
	Light->SetLightColor(FLinearColor(1.f, 0.48f, 0.12f));
	Light->SetAttenuationRadius(145.f);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
	if (bHit)
	{
		const FVector Origin = End + Normal * 2.f;
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const FVector Spark = FMath::VRandCone(Normal, 1.1f);
			Streak(Origin + Spark * 2.f, Origin + Spark * FMath::FRandRange(9.f, 24.f), 0.7f);
		}
	}
}
