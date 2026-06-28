#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BRCore/Types/BRCoreTypes.h"
#include "BRLootTableDefinition.generated.h"

/**
 * UBRLootTableDefinition
 * PrimaryDataAsset — defines weighted item spawn probabilities per tier.
 */
UCLASS(BlueprintType)
class BRINVENTORY_API UBRLootTableDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LootTable")
    ELootTier Tier = ELootTier::Common;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LootTable")
    TArray<FBRLootEntry> Entries;

    virtual FPrimaryAssetId GetPrimaryAssetId() const override
    {
        return FPrimaryAssetId(TEXT("LootTable"), GetFName());
    }
};
