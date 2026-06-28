#include "AbilitySystem/Attributes/UBRBaseAttributeSet.h"

#include "Net/UnrealNetwork.h"
#include "GameplayEffectExtension.h"
#include "GameplayEffect.h"

#include "BRCharacter/Character/ABRCharacterBase.h"

// ─────────────────────────────────────────────────────────────────────────────
UBRBaseAttributeSet::UBRBaseAttributeSet()
{
    // Set sensible defaults — overridden by DefaultAttributeEffect at spawn
    InitHealth(100.f);
    InitMaxHealth(100.f);
    InitShield(0.f);
    InitMaxShield(100.f);
    InitStamina(100.f);
    InitMoveSpeed(600.f);
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRBaseAttributeSet::PreAttributeChange(
    const FGameplayAttribute& Attribute, float& NewValue)
{
    Super::PreAttributeChange(Attribute, NewValue);

    // Clamp vitals to [0, Max] — runs before the change is committed
    if (Attribute == GetHealthAttribute())
    {
        NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
    }
    else if (Attribute == GetShieldAttribute())
    {
        NewValue = FMath::Clamp(NewValue, 0.f, GetMaxShield());
    }
    else if (Attribute == GetStaminaAttribute())
    {
        NewValue = FMath::Clamp(NewValue, 0.f, 100.f);
    }
    else if (Attribute == GetMoveSpeedAttribute())
    {
        NewValue = FMath::Max(0.f, NewValue);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRBaseAttributeSet::PostGameplayEffectExecute(
    const FGameplayEffectModCallbackData& Data)
{
    Super::PostGameplayEffectExecute(Data);

    const FGameplayEffectContextHandle& Context = Data.EffectSpec.GetContext();
    AActor* Instigator = Context.GetOriginalInstigator();

    // ── Incoming Damage meta attribute ───────────────────────────────
    if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
    {
        const float Damage = GetIncomingDamage();
        SetIncomingDamage(0.f);  // consume immediately

        if (Damage > 0.f)
        {
            ApplyDamageToShieldThenHealth(Damage, Instigator);
        }
    }

    // ── Incoming Heal meta attribute ──────────────────────────────────
    else if (Data.EvaluatedData.Attribute == GetIncomingHealAttribute())
    {
        const float Heal = GetIncomingHeal();
        SetIncomingHeal(0.f);

        if (Heal > 0.f)
        {
            const float NewHealth = FMath::Clamp(
                GetHealth() + Heal, 0.f, GetMaxHealth());
            SetHealth(NewHealth);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRBaseAttributeSet::ApplyDamageToShieldThenHealth(float DamageAmount,
                                                          AActor* DamageCauser)
{
    // Shield absorbs first
    if (GetShield() > 0.f)
    {
        const float ShieldAbsorb = FMath::Min(GetShield(), DamageAmount);
        SetShield(GetShield() - ShieldAbsorb);
        DamageAmount -= ShieldAbsorb;
    }

    // Remaining damage hits health
    if (DamageAmount > 0.f)
    {
        const float NewHealth = FMath::Clamp(
            GetHealth() - DamageAmount, 0.f, GetMaxHealth());
        SetHealth(NewHealth);

        // Trigger death when health reaches zero
        if (NewHealth <= 0.f)
        {
            if (ABRCharacterBase* Char =
                Cast<ABRCharacterBase>(GetOwningActor()))
            {
                if (Char->IsAlive())
                {
                    Char->HandleDeath(DamageCauser);
                }
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// RepNotify implementations — GAS macro requires these even if empty
void UBRBaseAttributeSet::OnRep_Health(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(UBRBaseAttributeSet, Health, OldValue);
}

void UBRBaseAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(UBRBaseAttributeSet, MaxHealth, OldValue);
}

void UBRBaseAttributeSet::OnRep_Shield(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(UBRBaseAttributeSet, Shield, OldValue);
}

void UBRBaseAttributeSet::OnRep_MaxShield(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(UBRBaseAttributeSet, MaxShield, OldValue);
}

void UBRBaseAttributeSet::OnRep_Stamina(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(UBRBaseAttributeSet, Stamina, OldValue);
}

void UBRBaseAttributeSet::OnRep_MoveSpeed(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(UBRBaseAttributeSet, MoveSpeed, OldValue);
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRBaseAttributeSet::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    // Attributes replicate to owner only — enemies don't see your exact HP
    DOREPLIFETIME_CONDITION_NOTIFY(UBRBaseAttributeSet, Health,
        COND_OwnerOnly, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(UBRBaseAttributeSet, MaxHealth,
        COND_OwnerOnly, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(UBRBaseAttributeSet, Shield,
        COND_OwnerOnly, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(UBRBaseAttributeSet, MaxShield,
        COND_OwnerOnly, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(UBRBaseAttributeSet, Stamina,
        COND_OwnerOnly, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(UBRBaseAttributeSet, MoveSpeed,
        COND_OwnerOnly, REPNOTIFY_Always);
}
