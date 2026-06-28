#include "Game/ADropPlaneManager.h"
#include "EngineUtils.h"
#include "BRCharacter/Character/ABRCharacterBase.h"
#include "BRCharacter/Movement/UBRCharacterMovementComponent.h"

ADropPlaneManager::ADropPlaneManager()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
}

void ADropPlaneManager::BeginDropSequence()
{
    SetActorLocation(FlightStartOffset);
    // Full flight logic implemented in Blueprint subclass via tick
    // C++ provides the data contract; BP animates the mesh and path
}

void ADropPlaneManager::ForceEjectAll()
{
    for (TActorIterator<ABRCharacterBase> It(GetWorld()); It; ++It)
    {
        ABRCharacterBase* Char = *It;
        if (!Char->IsAlive()) continue;

        if (UBRCharacterMovementComponent* CMC =
            Cast<UBRCharacterMovementComponent>(Char->GetCharacterMovement()))
        {
            CMC->DeployParachute();
        }
    }
}
