#include "ArenaRobotVisual.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

void FArenaRobotVisual::Configure(USkeletalMeshComponent* Mesh, float HalfHeight, bool bAlly)
{
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Art/Characters/SK_Robot"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Wait(TEXT("/Game/Art/Characters/A_Idle"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Run(TEXT("/Game/Art/Characters/A_Running"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Punch(TEXT("/Game/Art/Characters/A_Punch"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Fall(TEXT("/Game/Art/Characters/A_Death"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Blue(TEXT("/Game/Art/Materials/MI_Ally"));
	Idle = Wait.Object;
	Running = Run.Object;
	Strike = Punch.Object;
	Death = Fall.Object;
	Mesh->SetSkeletalMesh(Body.Object);
	Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	Mesh->SetRelativeScale3D(FVector(0.72f, 0.72f, (HalfHeight * 2.f) / 180.f));
	Mesh->SetRelativeRotation(FRotator(0, -90, 0));
	Mesh->SetRelativeLocation(FVector(0, 0, -HalfHeight));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	if (bAlly)
	{
		Mesh->SetOwnerNoSee(true);
		Mesh->SetMaterialByName(TEXT("Main"), Blue.Object);
	}
}

void FArenaRobotVisual::Attack(float Now)
{
	StrikeUntil = Now + (Strike ? Strike->GetPlayLength() : 0.f);
}

void FArenaRobotVisual::Update(USkeletalMeshComponent* Mesh, bool bAlive, bool bMoving, float Now)
{
	UAnimSequence* Next = bMoving ? Running.Get() : Idle.Get();
	if (!bAlive)
	{
		Next = Death;
	}
	else if (Now < StrikeUntil)
	{
		Next = Strike;
	}
	if (Next && Next != Active)
	{
		Mesh->PlayAnimation(Next, Next == Idle || Next == Running);
		Active = Next;
	}
}
