#pragma once

#include "CoreTypes.h"

class AActor;
class UMaterialInterface;
class UProceduralMeshComponent;

/** Attach exported scenery to an existing actor. Kind 0 = deck, 1 = gate, 2 = coffer.
 *  Returns false without hiding any geometry if the optional OBJ is unavailable.
 */
bool DWAttachBlender(AActor* Owner, UMaterialInterface* Ink, int32 Kind);

/** Returns an unattached, unregistered component in the original rest coordinates.
 *  The caller sets its attachment and transform before RegisterComponent().
 *  Indices 0–4 correspond to Quarrel, Mantle, Sword, Shield and Crown.
 */
UProceduralMeshComponent* DWLoadAccessory(AActor* Owner, UMaterialInterface* Ink, int32 Index);
