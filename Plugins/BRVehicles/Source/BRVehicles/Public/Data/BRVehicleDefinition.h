#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BRVehicleDefinition.generated.h"

/**
 * UBRVehicleDefinition
 * Tuning DataAsset for a vehicle type — set on ABRVehicleBase.
 */
UCLASS(BlueprintType)
class BRVEHICLES_API UBRVehicleDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle")
    float MaxHealthPoints = 1000.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle")
    int32 SeatCount = 4;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle")
    float MaxSpeed = 2000.f;

    virtual FPrimaryAssetId GetPrimaryAssetId() const override
    {
        return FPrimaryAssetId(TEXT("VehicleDefinition"), GetFName());
    }
};
