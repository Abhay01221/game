#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "UBRInventoryScreenWidget.generated.h"

class ABRCharacterBase;

/**
 * UBRInventoryScreenWidget
 * C++ base for the inventory screen. Blueprint subclass owns UMG layout.
 * C++ owns initialization and character binding.
 */
UCLASS(Abstract)
class BRUI_API UBRInventoryScreenWidget : public UCommonActivatableWidget
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="BR|UI")
    void InitializeForCharacter(ABRCharacterBase* InCharacter);

    UFUNCTION(BlueprintImplementableEvent, Category="BR|UI")
    void RefreshSlot(int32 SlotIndex);

    UFUNCTION(BlueprintImplementableEvent, Category="BR|UI")
    void OnInventoryRefreshed();

protected:
    UPROPERTY(BlueprintReadOnly, Category="BR|UI")
    TObjectPtr<ABRCharacterBase> TrackedCharacter;
};
