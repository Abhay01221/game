#include "AbilitySystem/UBRAbilitySystemComponent.h"

UBRAbilitySystemComponent::UBRAbilitySystemComponent()
{
    SetIsReplicatedByDefault(true);
}

void UBRAbilitySystemComponent::AbilityInputTagPressed(
    const FGameplayTag& InputTag)
{
    // Find specs with matching DynamicAbilityTags or input tag and try activate
    for (const FGameplayAbilitySpec& Spec : GetActivatableAbilities())
    {
        if (Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
        {
            TryActivateAbility(Spec.Handle);
        }
    }
}

void UBRAbilitySystemComponent::AbilityInputTagReleased(
    const FGameplayTag& InputTag)
{
    for (const FGameplayAbilitySpec& Spec : GetActivatableAbilities())
    {
        if (Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag) &&
            Spec.IsActive())
        {
            AbilitySpecInputReleased(const_cast<FGameplayAbilitySpec&>(Spec));
        }
    }
}

bool UBRAbilitySystemComponent::IsAbilityActive(
    const FGameplayTag& AbilityTag) const
{
    for (const FGameplayAbilitySpec& Spec : GetActivatableAbilities())
    {
        if (Spec.Ability &&
            Spec.Ability->AbilityTags.HasTagExact(AbilityTag) &&
            Spec.IsActive())
        {
            return true;
        }
    }
    return false;
}
