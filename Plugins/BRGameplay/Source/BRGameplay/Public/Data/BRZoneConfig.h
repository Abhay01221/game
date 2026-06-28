#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BRCore/Types/BRCoreTypes.h"
#include "BRZoneConfig.generated.h"

/**
 * UBRZoneConfig
 * PrimaryDataAsset — all zone phases for a match. Set on ASafeZoneManager.
 */
UCLASS(BlueprintType)
class BRGAMEPLAY_API UBRZoneConfig : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Zone")
    TArray<FBRZonePhaseData> Phases;

    virtual FPrimaryAssetId GetPrimaryAssetId() const override
    {
        return FPrimaryAssetId(TEXT("ZoneConfig"), GetFName());
    }
};
