#include "Abilities/BRGA_Reload.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"

#include "BRCharacter/Character/ABRCharacterBase.h"
#include "BRCombat/Weapons/BRWeaponComponent.h"

// ─────────────────────────────────────────────────────────────────────────────
UBRGA_Reload::UBRGA_Reload()
{
    InstancingPolicy  = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerInitiated;

    // Reload is interrupted by death or vehicle entry
    CancelAbilitiesWithTag.AddTag(
        FGameplayTag::RequestGameplayTag(TEXT("Ability.Combat")));
    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(TEXT("State.Dead")));
    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(TEXT("State.Reloading")));
}

// ─────────────────────────────────────────────────────────────────────────────
bool UBRGA_Reload::CanActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayTagContainer* SourceTags,
    const FGameplayTagContainer* TargetTags,
    FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!Super::CanActivateAbility(Handle, ActorInfo,
        SourceTags, TargetTags, OptionalRelevantTags)) return false;

    const ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get());
    if (!Char) return false;

    const UWeaponComponent* WC = Char->GetWeaponComponent();
    return WC && WC->TryReload();  // checks reserve ammo + not full mag
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_Reload::ActivateAbility(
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

    // Add reloading tag — blocks fire ability
    ActorInfo->AbilitySystemComponent->AddLooseGameplayTag(ReloadingTag);

    if (!ReloadMontage)
    {
        // No montage configured — instant reload (fallback for testing)
        if (ABRCharacterBase* Char =
            Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get()))
        {
            if (UWeaponComponent* WC = Char->GetWeaponComponent())
            {
                WC->CommitReload();
            }
        }
        ActorInfo->AbilitySystemComponent->RemoveLooseGameplayTag(ReloadingTag);
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    // 1. Wait for the "ReloadCommit" anim notify — swap mag at correct frame
    UAbilityTask_WaitGameplayEvent* CommitTask =
        UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
            this,
            FGameplayTag::RequestGameplayTag(TEXT("AnimNotify.ReloadCommit")));

    CommitTask->EventReceived.AddDynamic(
        this, &UBRGA_Reload::OnReloadCommitNotify_Task);
    CommitTask->ReadyForActivation();

    // 2. Play the full montage — end ability when it finishes or is interrupted
    UAbilityTask_PlayMontageAndWait* MontageTask =
        UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
            this, TEXT("Reload"), ReloadMontage);

    MontageTask->OnCompleted.AddDynamic(this, &UBRGA_Reload::OnReloadMontageCompleted);
    MontageTask->OnInterrupted.AddDynamic(this, &UBRGA_Reload::OnReloadMontageInterrupted);
    MontageTask->OnCancelled.AddDynamic(this, &UBRGA_Reload::OnReloadMontageInterrupted);
    MontageTask->ReadyForActivation();
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_Reload::OnReloadMontageCompleted()
{
    const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
    if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
    {
        ActorInfo->AbilitySystemComponent->RemoveLooseGameplayTag(ReloadingTag);
    }
    EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(),
        GetCurrentActivationInfo(), true, false);
}

void UBRGA_Reload::OnReloadMontageInterrupted()
{
    const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
    if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
    {
        ActorInfo->AbilitySystemComponent->RemoveLooseGameplayTag(ReloadingTag);
    }
    EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(),
        GetCurrentActivationInfo(), true, true);
}

void UBRGA_Reload::OnReloadCommitNotify(FName NotifyName,
    const FBranchingPointNotifyPayload& Payload)
{
    if (ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(GetAvatarActorFromActorInfo()))
    {
        if (UWeaponComponent* WC = Char->GetWeaponComponent())
        {
            WC->CommitReload();
        }
    }
}

// Internal GAS task callback signature differs from raw anim notify
void UBRGA_Reload::OnReloadCommitNotify_Task(FGameplayEventData Payload)
{
    if (ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(GetAvatarActorFromActorInfo()))
    {
        if (UWeaponComponent* WC = Char->GetWeaponComponent())
        {
            WC->CommitReload();
        }
    }
}
