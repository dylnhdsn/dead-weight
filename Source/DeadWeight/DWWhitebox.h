#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DWWhitebox.generated.h"

class UMaterialInterface;
class UProceduralMeshComponent;

/** Continuous three-lane test stage. Lane obstruction and movement are owned by the simulation. */
UCLASS()
class DEADWEIGHT_API ADWWhitebox : public AActor
{
    GENERATED_BODY()
public:
    ADWWhitebox();
    void Setup(UMaterialInterface* Material);
    void Animate(float CameraX, float Time);

private:
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Deck;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Arcade;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Gallery;
};
