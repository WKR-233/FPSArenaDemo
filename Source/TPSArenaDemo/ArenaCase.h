#pragma once
#include "CoreMinimal.h"

struct FArenaGun
{
	TCHAR AssetId;
	const TCHAR* Name;
	const TCHAR* AmmoName;
	float Damage, Interval, Kick;
	int32 Capacity;
	FIntPoint Pos, Size;
	bool bRotated = false;
	int32 StackLimit() const { return 3*Capacity; }
};

namespace ArenaCase
{
	// 背包存档、快捷键和联机弹药数组共用这个顺序。
	inline const FArenaGun Guns[] = {
		{'p', TEXT("P-16  PULSE"),   TEXT("P-16"), 35, .18f, 1.00f, 30, {0,0}, {5,2}},
		{'e', TEXT("E-07  LANCER"),  TEXT("E-07"), 85, .85f, 2.20f,  5, {6,0}, {7,2}},
		{'f', TEXT("F-12  SCOUT"),   TEXT("F-12"), 52, .32f, 1.45f, 15, {4,4}, {6,2}},
		{'b', TEXT("B-02  COMPACT"), TEXT("B-02"), 24, .22f,  .65f, 12, {2,2}, {3,2}},
		{'a', TEXT("A-09  SIDEARM"), TEXT("A-09"), 42, .40f, 1.65f,  8, {0,3}, {4,2}, true},
		{'g', TEXT("G-04  RANGER"),  TEXT("G-04"), 18, .08f,  .55f, 40, {9,6}, {4,2}}
	};
	inline constexpr int32 GunCount = UE_ARRAY_COUNT(Guns);
	inline const FIntPoint CaseSize(13,8), KitSize(2,2);
	inline constexpr int32 KitLimit = 5;
}
