#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "GameplayTagContainer.h"
#include "UBRItemInstance.generated.h"

class UBRItemDefinition;

/**
 * UBRItemInstance
 * Runtime representation of one item — holds definition ref + mutable state.
 * Not an actor: lives inside UInventoryComponent slot array.
 */
UCLASS(BlueprintType)
class BRINVENTORY_API UBRItemInstance : public UObject
{
    GENERATED_BODY()
public:
    /** Resolve definition from AssetManager via ItemTag and cache it */
    bool InitFromTag(const FGameplayTag& InItemTag);

    /** Direct init when spawning from a known definition */
    void InitFromDefinition(UBRItemDefinition* InDefinition);

    UFUNCTION(BlueprintPure, Category="BR|Item")
    UBRItemDefinition* GetDefinition() const { return Definition; }

    UFUNCTION(BlueprintPure, Category="BR|Item")
    FGameplayTag GetItemTag() const;

protected:
    UPROPERTY()
    TObjectPtr<UBRItemDefinition> Definition;
};
