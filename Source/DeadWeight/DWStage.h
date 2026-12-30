#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DWStage.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;

/** Cosmetic only. Gameplay is simulated in three X tracks at Y = -430, 0, 430. */
UCLASS()
class DEADWEIGHT_API ADWStage : public AActor
{
    GENERATED_BODY()
public:
    ADWStage();
    void Setup(UMaterialInterface* Material);
    void Animate(float CameraX, float Time);

private:
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Causeway;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Ruins;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Embers;
    TArray<FVector> Braziers;
    TArray<FVector> Standards;
};
