#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "UBRAbilitySystemComponent.generated.h"

/**
 * UBRAbilitySystemComponent
 * Thin extension of UAbilitySystemComponent — provides tag helpers
 * and GameplayCue routing helpers used across BRCombat and BRCharacter.
 */
UCLASS(ClassGroup=(BR), meta=(BlueprintSpawnableComponent))
class BRCHARACTER_API UBRAbilitySystemComponent : public UAbilitySystemComponent
{
    GENERATED_BODY()
public:
    UBRAbilitySystemComponent();

    /** Convenience: activate ability by gameplay tag input binding */
    void AbilityInputTagPressed(const FGameplayTag& InputTag);
    void AbilityInputTagReleased(const FGameplayTag& InputTag);

    /** Returns true if any ability with the given tag is currently active */
    UFUNCTION(BlueprintPure, Category="BR|AbilitySystem")
    bool IsAbilityActive(const FGameplayTag& AbilityTag) const;
};
