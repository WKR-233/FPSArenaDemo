#pragma once
#include "Styling/CoreStyle.h"

namespace ArenaUI
{
	inline const FLinearColor White = FLinearColor(FColor(244,246,248));
	inline const FLinearColor Charcoal = FLinearColor(FColor(12,16,20));
	inline const FLinearColor Red = FLinearColor(FColor(224,75,62));
	inline FSlateFontInfo Font(int32 Size, FName Face=TEXT("Regular"), int32 Tracking=0)
	{
		auto Info = FCoreStyle::GetDefaultFontStyle(Face, Size);
		Info.LetterSpacing = Tracking;
		return Info;
	}
}
