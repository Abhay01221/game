#include "Abilities/BRGA_ADS.h"

#include "AbilitySystemComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"

#include "BRCharacter/Character/ABRCharacterBase.h"
#include "BRCombat/Weapons/BRWeaponComponent.h"
#include "BRCombat/Data/BRWeaponDefinition.h"

// ─────────────────────────────────────────────────────────────────────────────
UBRGA_ADS::UBRGA_ADS()
{
    InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(TEXT("State.Dead")));
    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(TEXT("State.Prone")));
    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(TEXT("State.InVehicle")));
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_ADS::ActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    // Apply ADS GE (reduces spread, lowers move speed)
    if (ADSEffect)
    {
        FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(ADSEffect);
        ADSEffectHandle = ApplyGameplayEffectSpecToOwner(
            Handle, ActorInfo, ActivationInfo, Spec);
    }

    // Tell WeaponComponent we're in ADS for spread calculations
    if (ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get()))
    {
        if (UWeaponComponent* WC = Char->GetWeaponComponent())
        {
            WC->BeginADS();

            // Override FOV from weapon definition if available
            const UBRWeaponDefinition* Def = WC->GetWeaponDefinition();
            if (Def && Def->ADSFieldOfView > 0.f)
            {
                SetCameraFOV(Def->ADSFieldOfView, ActorInfo);
            }
            else
            {
                SetCameraFOV(ADSFieldOfView, ActorInfo);
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_ADS::InputReleased(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo)
{
    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_ADS::EndAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    bool bReplicateEndAbility, bool bWasCancelled)
{
    // Remove ADS GE
    if (ADSEffectHandle.IsValid() && ActorInfo->AbilitySystemComponent.IsValid())
    {
        ActorInfo->AbilitySystemComponent->RemoveActiveGameplayEffect(
            ADSEffectHandle);
    }

    // Restore camera FOV and weapon spread
    if (ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get()))
    {
        if (UWeaponComponent* WC = Char->GetWeaponComponent())
        {
            WC->EndADS();
        }
        SetCameraFOV(90.f, ActorInfo);  // restore default FOV
    }

    Super::EndAbility(Handle, ActorInfo, ActivationInfo,
        bReplicateEndAbility, bWasCancelled);
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_ADS::SetCameraFOV(float TargetFOV,
    const FGameplayAbilityActorInfo* ActorInfo)
{
    if (!ActorInfo) return;

    const ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get());
    if (!Char) return;

    // Find camera component — PlayerCharacter has one, BotCharacter does not
    if (UCameraComponent* Camera =
        Char->FindComponentByClass<UCameraComponent>())
    {
        // Actual interp happens in the player character tick via stored target
        // We set target FOV here; camera component lerps in character's Tick
        Camera->SetFieldOfView(TargetFOV);
    }
}
