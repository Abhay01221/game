#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "BRGA_Reload.generated.h"

/**
 * UBRGA_Reload
 * Montage-driven reload ability.
 * Blueprint subclass assigns the AnimMontage asset — C++ owns the logic.
 * CommitReload() is called at the anim notify "ReloadCommit" via task.
 */
UCLASS()
class BRCOMBAT_API UBRGA_Reload : public UGameplayAbility
{
    GENERATED_BODY()

public:
    UBRGA_Reload();

    virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayTagContainer* SourceTags,
        const FGameplayTagContainer* TargetTags,
        FGameplayTagContainer* OptionalRelevantTags) const override;

    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData) override;

protected:
    /** Set in Blueprint subclass — weapon-class-specific reload montage */
    UPROPERTY(EditDefaultsOnly, Category="BR|Ability|Reload")
    TObjectPtr<UAnimMontage> ReloadMontage;

    /** GE applied when reload completes — sets tag State.Reloading false */
    UPROPERTY(EditDefaultsOnly, Category="BR|Ability|Reload")
    FGameplayTag ReloadingTag;

    UFUNCTION()
    void OnReloadMontageCompleted();

    UFUNCTION()
    void OnReloadMontageInterrupted();

    /** Called at anim notify — actually swaps mag */
    UFUNCTION()
    void OnReloadCommitNotify(FName NotifyName, const FBranchingPointNotifyPayload& Payload);

    /** Called by WaitGameplayEvent task at the anim-notify gameplay event */
    UFUNCTION()
    void OnReloadCommitNotify_Task(FGameplayEventData Payload);
};
