#include "Player/ABRPlayerController.h"

// HUD class forward-declared — cast done at runtime to avoid circular dep
// BRUI depends on BRGameplay, so BRGameplay cannot include BRUI headers.
#include "GameFramework/HUD.h"
#include "BRCharacter/Character/ABRCharacterBase.h"

void ABRPlayerController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    // Notify HUD without a direct BRUI include — use blueprint-callable interface
    // The HUD will bind to the character via OnCharacterDied delegate
    if (ABRCharacterBase* Char = Cast<ABRCharacterBase>(InPawn))
    {
        // HUD receives this via GameState or direct delegate in BP subclass
        (void)Char;
    }
}

void ABRPlayerController::OnUnPossess()
{
    Super::OnUnPossess();
}
