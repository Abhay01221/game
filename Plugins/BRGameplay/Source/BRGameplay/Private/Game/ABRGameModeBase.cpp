#include "Game/ABRGameModeBase.h"
#include "Game/ABRGameState.h"
#include "Player/ABRPlayerState.h"
#include "Player/ABRPlayerController.h"

ABRGameModeBase::ABRGameModeBase()
{
    GameStateClass      = ABRGameState::StaticClass();
    PlayerStateClass    = ABRPlayerState::StaticClass();
    PlayerControllerClass = ABRPlayerController::StaticClass();
}
