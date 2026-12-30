#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DWRelics.generated.h"

class UMaterialInterface;
class UProceduralMeshComponent;

/** Cosmetic world props and combat effects. All animations are sampled from game time. */
UCLASS()
class DEADWEIGHT_API ADWRelics : public AActor
{
    GENERATED_BODY()

public:
    ADWRelics();
    void Setup(UMaterialInterface* Material, int32 Kind);
    void Animate(float Time, float Progress);

private:
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Model;
    int32 Design = 0;
    int32 LastCount = 0;
    TArray<FVector> Points;
    TArray<FVector2D> UVs;
    TArray<FColor> Colors;
    TArray<int32> Faces;
};
