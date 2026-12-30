#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DWMannequin.generated.h"

class USkeletalMeshComponent;
class UAnimSequence;
class UMaterialInterface;
class UProceduralMeshComponent;

/** A client-side articulated study of the combat skeleton, in centimetres. */
UCLASS()
class DEADWEIGHT_API ADWMannequin : public AActor
{
    GENERATED_BODY()
public:
    ADWMannequin();
    void Setup(UMaterialInterface* Material, int32 Style);
    void Equip(int32 Bag) { Gear = Bag & 31; }
    void Customize(int32 Dye, int32 Skin, int32 Build);
    void Pose(int32 Facing, int32 Action, float Phase, float Time, float Speed, float Flash);

private:
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Body;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Character;
    UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Motions;
    int ActiveMotion=-1, SkinIndex=1;
    void LoadCharacter();
    void SampleCharacter(int Facing,int Action,double Phase,float Time,float Speed,float Flash,double Height,double Bulk);
    FVector Grip(const FName& Name) const;
    int32 Form = 0;
    int32 Gear = 0;
    int32 Shape = 0;
    int32 DyeIndex = 0;
    int32 PointCount = 0;
    TArray<FVector> Points;
    TArray<FColor> Colors;
    TArray<int32> Indices;
};
