#include "ArenaNavigation.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "NavigationSystem.h"
#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
#endif

void ArenaNavigation::RefreshAuthoredGeometry(UWorld* World)
{
	auto* System = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!System) return;

	// 组件加载时，静态网格体可能还没编译完。
	// 补齐导航八叉树里缺失的条目，避免重建时漏掉这些表面。
	bool bNeedsBuild = !World->IsGameWorld();
	TActorIterator<APlayerStart> Start(World);
	FNavLocation Projected;
	if (Start && !System->ProjectPointToNavigation(Start->GetActorLocation(), Projected, FVector(60, 60, 200)))
	{
		bNeedsBuild = true;
	}
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		UStaticMeshComponent* Comp = It->GetStaticMeshComponent();
		if (Comp->IsNavigationRelevant() && (bNeedsBuild || !System->GetDataForElement(FNavigationElementHandle(Comp))))
		{
			Comp->SetCanEverAffectNavigation(false);
			Comp->SetCanEverAffectNavigation(true);
			bNeedsBuild = true;
		}
	}
	if (bNeedsBuild)
	{
		System->Build();
	}
}

#if WITH_EDITOR
static FAutoConsoleCommandWithWorld BakeArenaNavigation(TEXT("Arena.BakeNavigation"),
	TEXT("Register placed level geometry and bake the current arena navigation."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		ArenaNavigation::RefreshAuthoredGeometry(World);
		World->MarkPackageDirty();
	}));
#endif
