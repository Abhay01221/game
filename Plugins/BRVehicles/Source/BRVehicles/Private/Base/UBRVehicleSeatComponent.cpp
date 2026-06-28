#include "Base/UBRVehicleSeatComponent.h"

UBRVehicleSeatComponent::UBRVehicleSeatComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

FName UBRVehicleSeatComponent::GetSeatSocket(int32 SeatIndex) const
{
    if (SeatSockets.IsValidIndex(SeatIndex))
    {
        return SeatSockets[SeatIndex];
    }
    return TEXT("S_Seat_Driver");
}
