#pragma once
#include "GameFramework/CharacterMovementComponent.h"
#include "ArenaTraversal.generated.h"

UCLASS()
class UArenaTraversal : public UCharacterMovementComponent
{
	GENERATED_BODY()
public:
	enum : uint8 { Release, Hang, Climb, Vault, LowMount, MidMount };
	double CrossingDistance() const;
	FVector EdgeAt(const FVector& Position) const;
	uint8 FindEdge(FVector& OutEdge, FVector& OutNormal) const;
	void BeginMove(FVector Point, FVector Outward, uint8 Mode);
	UPROPERTY(Replicated) FVector Edge = FVector::ZeroVector;
	UPROPERTY(Replicated) FVector Normal = FVector::ZeroVector;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Props) const override;
private:
	virtual void PhysCustom(float Dt, int32 Iterations) override;
};
