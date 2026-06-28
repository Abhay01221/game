#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "UBRCombatAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName)           \
    GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName)               \
    GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName)               \
    GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * UBRCombatAttributeSet
 * Damage multipliers and range modifiers — applied by weapons and attachments.
 */
UCLASS()
class BRCHARACTER_API UBRCombatAttributeSet : public UAttributeSet
{
    GENERATED_BODY()
public:
    UBRCombatAttributeSet();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_DamageMultiplier,
              Category="BR|Combat")
    FGameplayAttributeData DamageMultiplier;
    ATTRIBUTE_ACCESSORS(UBRCombatAttributeSet, DamageMultiplier)

    UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_HeadshotMultiplier,
              Category="BR|Combat")
    FGameplayAttributeData HeadshotMultiplier;
    ATTRIBUTE_ACCESSORS(UBRCombatAttributeSet, HeadshotMultiplier)

protected:
    UFUNCTION() void OnRep_DamageMultiplier(const FGameplayAttributeData& Old);
    UFUNCTION() void OnRep_HeadshotMultiplier(const FGameplayAttributeData& Old);
};
