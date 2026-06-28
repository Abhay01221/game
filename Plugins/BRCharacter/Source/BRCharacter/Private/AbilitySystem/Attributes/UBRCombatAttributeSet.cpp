#include "AbilitySystem/Attributes/UBRCombatAttributeSet.h"
#include "Net/UnrealNetwork.h"

UBRCombatAttributeSet::UBRCombatAttributeSet()
{
    InitDamageMultiplier(1.f);
    InitHeadshotMultiplier(2.f);
}

void UBRCombatAttributeSet::OnRep_DamageMultiplier(const FGameplayAttributeData& Old)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(UBRCombatAttributeSet, DamageMultiplier, Old);
}

void UBRCombatAttributeSet::OnRep_HeadshotMultiplier(const FGameplayAttributeData& Old)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(UBRCombatAttributeSet, HeadshotMultiplier, Old);
}

void UBRCombatAttributeSet::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION_NOTIFY(UBRCombatAttributeSet, DamageMultiplier,
        COND_OwnerOnly, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(UBRCombatAttributeSet, HeadshotMultiplier,
        COND_OwnerOnly, REPNOTIFY_Always);
}
