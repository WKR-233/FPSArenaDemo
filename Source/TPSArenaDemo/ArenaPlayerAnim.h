#pragma once
#include "Animation/AnimInstance.h"
#include "ArenaPlayerAnim.generated.h"

UCLASS(Transient)
class UArenaPlayerAnim : public UAnimInstance
{
    GENERATED_BODY()
public:
    UArenaPlayerAnim();
    UPROPERTY() TObjectPtr<UAnimSequence> EquipClip;
    UPROPERTY() TObjectPtr<UAnimSequence> ReloadClip;
    UPROPERTY() TObjectPtr<UAnimSequence> VaultClip;
    UPROPERTY() TObjectPtr<UAnimSequence> FallClip;
    UPROPERTY() TObjectPtr<UAnimSequence> CatchClip;
    UPROPERTY() TObjectPtr<UAnimSequence> HangClip;
    UPROPERTY() TObjectPtr<UAnimSequence> ShimmyClip;
    UPROPERTY() TObjectPtr<UAnimSequence> PullUpClip;
private:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};
