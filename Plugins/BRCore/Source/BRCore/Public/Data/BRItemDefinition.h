#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "BRItemDefinition.generated.h"

/**
 * UBRItemDefinition
 * Base PrimaryDataAsset for every item in the game.
 * Subclassed by UBRWeaponDefinition, consumables, attachments, etc.
 */
UCLASS(BlueprintType)
class BRCORE_API UBRItemDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    /** Unique tag — used as inventory key and ammo type reference */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Item")
    FGameplayTag ItemTag;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Item")
    FText DisplayName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Item")
    UTexture2D* Icon = nullptr;

    /** Weight in kg — contributes to inventory budget */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Item", meta=(ClampMin="0"))
    float WeightKg = 0.5f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Item", meta=(ClampMin="1"))
    int32 MaxStackSize = 1;

    virtual FPrimaryAssetId GetPrimaryAssetId() const override
    {
        return FPrimaryAssetId(TEXT("ItemDefinition"), GetFName());
    }
};
