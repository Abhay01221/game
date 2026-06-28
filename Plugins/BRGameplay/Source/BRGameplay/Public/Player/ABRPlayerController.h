#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ABRPlayerController.generated.h"

class ABRHUD;

/**
 * ABRPlayerController
 * Handles input mode switching and spectator transitions.
 */
UCLASS()
class BRGAMEPLAY_API ABRPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;
};
