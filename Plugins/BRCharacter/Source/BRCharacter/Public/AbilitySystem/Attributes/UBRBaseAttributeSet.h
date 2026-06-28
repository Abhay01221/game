#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "UBRBaseAttributeSet.generated.h"

// Boilerplate macro — generates getter, setter, and initter for each attribute
#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName)           \
    GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName)               \
    GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName)               \
    GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * UBRBaseAttributeSet
 * Core vitals for every character. Pre/PostGameplayEffectExecute enforces
 * clamping and routes death notification — never manipulate directly.
 */
UCLASS()
class BRCHARACTER_API UBRBaseAttributeSet : public UAttributeSet
{
    GENERATED_BODY()

public:
    UBRBaseAttributeSet();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    virtual void PreAttributeChange(const FGameplayAttribute& Attribute,
                                     float& NewValue) override;

    virtual void PostGameplayEffectExecute(
        const FGameplayEffectModCallbackData& Data) override;

    // ── Vitals ────────────────────────────────────────────────────────

    UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_Health,
              Category="BR|Attributes")
    FGameplayAttributeData Health;
    ATTRIBUTE_ACCESSORS(UBRBaseAttributeSet, Health)

    UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_MaxHealth,
              Category="BR|Attributes")
    FGameplayAttributeData MaxHealth;
    ATTRIBUTE_ACCESSORS(UBRBaseAttributeSet, MaxHealth)

    UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_Shield,
              Category="BR|Attributes")
    FGameplayAttributeData Shield;
    ATTRIBUTE_ACCESSORS(UBRBaseAttributeSet, Shield)

    UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_MaxShield,
              Category="BR|Attributes")
    FGameplayAttributeData MaxShield;
    ATTRIBUTE_ACCESSORS(UBRBaseAttributeSet, MaxShield)

    UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_Stamina,
              Category="BR|Attributes")
    FGameplayAttributeData Stamina;
    ATTRIBUTE_ACCESSORS(UBRBaseAttributeSet, Stamina)

    UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_MoveSpeed,
              Category="BR|Attributes")
    FGameplayAttributeData MoveSpeed;
    ATTRIBUTE_ACCESSORS(UBRBaseAttributeSet, MoveSpeed)

    /** Incoming damage — meta attribute, not replicated, consumed each GE */
    UPROPERTY(BlueprintReadOnly, Category="BR|Attributes")
    FGameplayAttributeData IncomingDamage;
    ATTRIBUTE_ACCESSORS(UBRBaseAttributeSet, IncomingDamage)

    /** Incoming heal — meta attribute, consumed each GE */
    UPROPERTY(BlueprintReadOnly, Category="BR|Attributes")
    FGameplayAttributeData IncomingHeal;
    ATTRIBUTE_ACCESSORS(UBRBaseAttributeSet, IncomingHeal)

protected:
    UFUNCTION()
    void OnRep_Health(const FGameplayAttributeData& OldValue);
    UFUNCTION()
    void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);
    UFUNCTION()
    void OnRep_Shield(const FGameplayAttributeData& OldValue);
    UFUNCTION()
    void OnRep_MaxShield(const FGameplayAttributeData& OldValue);
    UFUNCTION()
    void OnRep_Stamina(const FGameplayAttributeData& OldValue);
    UFUNCTION()
    void OnRep_MoveSpeed(const FGameplayAttributeData& OldValue);

private:
    /** Drain shield before health, then apply remaining to health */
    void ApplyDamageToShieldThenHealth(float DamageAmount,
                                        AActor* DamageCauser);
};
