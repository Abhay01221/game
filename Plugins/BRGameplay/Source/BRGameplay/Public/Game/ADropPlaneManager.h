#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ADropPlaneManager.generated.h"

/**
 * ADropPlaneManager
 * Controls the drop plane flight path and player parachute deployment sequence.
 */
UCLASS()
class BRGAMEPLAY_API ADropPlaneManager : public AActor
{
    GENERATED_BODY()
public:
    ADropPlaneManager();

    /** Called by GameMode to start the plane flying across the map */
    UFUNCTION(BlueprintCallable, Category="BR|DropPlane")
    void BeginDropSequence();

    /** Force-ejects all players still on the plane */
    UFUNCTION(BlueprintCallable, Category="BR|DropPlane")
    void ForceEjectAll();

protected:
    UPROPERTY(EditDefaultsOnly, Category="BR|DropPlane")
    float FlightSpeed = 3000.f;   // cm/s

    UPROPERTY(EditDefaultsOnly, Category="BR|DropPlane")
    FVector FlightStartOffset  = FVector(-150000.f, 0.f, 10000.f);

    UPROPERTY(EditDefaultsOnly, Category="BR|DropPlane")
    FVector FlightEndOffset    = FVector( 150000.f, 0.f, 10000.f);
};
