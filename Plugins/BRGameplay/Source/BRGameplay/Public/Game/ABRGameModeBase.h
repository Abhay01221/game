#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ABRGameModeBase.generated.h"

/**
 * ABRGameModeBase
 * Shared base for all BR game modes — holds common defaults and helpers.
 */
UCLASS(Abstract)
class BRGAMEPLAY_API ABRGameModeBase : public AGameModeBase
{
    GENERATED_BODY()
public:
    ABRGameModeBase();
};
