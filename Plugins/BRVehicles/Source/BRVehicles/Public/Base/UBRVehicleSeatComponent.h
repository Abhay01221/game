#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UBRVehicleSeatComponent.generated.h"

/**
 * UBRVehicleSeatComponent
 * Manages seat socket names for a vehicle — data-only component.
 * ABRVehicleBase queries this to find the correct attach socket per seat index.
 */
UCLASS(ClassGroup=(BR), meta=(BlueprintSpawnableComponent))
class BRVEHICLES_API UBRVehicleSeatComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UBRVehicleSeatComponent();

    /** Returns the skeletal mesh socket name for a given seat index */
    UFUNCTION(BlueprintPure, Category="BR|Vehicle")
    FName GetSeatSocket(int32 SeatIndex) const;

protected:
    /** Socket names per seat — index 0 = driver, 1+ = passengers */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="BR|Vehicle")
    TArray<FName> SeatSockets = { TEXT("S_Seat_Driver"),
                                   TEXT("S_Seat_Passenger_FR"),
                                   TEXT("S_Seat_Passenger_RL"),
                                   TEXT("S_Seat_Passenger_RR") };
};
