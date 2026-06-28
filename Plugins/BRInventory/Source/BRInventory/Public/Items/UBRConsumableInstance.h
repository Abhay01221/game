#pragma once
#include "CoreMinimal.h"
#include "Items/UBRItemInstance.h"
#include "UBRConsumableInstance.generated.h"

/** UBRConsumableInstance — tracks remaining uses for bandages, energy drinks */
UCLASS(BlueprintType)
class BRINVENTORY_API UBRConsumableInstance : public UBRItemInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly, Category="BR|Consumable")
    int32 RemainingUses = 1;
};
