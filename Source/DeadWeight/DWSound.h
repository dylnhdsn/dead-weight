#pragma once

#include "CoreMinimal.h"

// Game thread. 1 knife, 2 block, 3 projectile, 4 loot, 5 death,
// 6 extraction, 7 heavy swing, 8 burst, 9 menu confirm.
DEADWEIGHT_API void DWPlaySound(UObject* Context, int32 Cue);
