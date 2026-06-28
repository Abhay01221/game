#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "BRGA_ADS.generated.h"

/**
 * UBRGA_ADS
 * Aim-down-sights: holds until input released, modifies camera FOV and
 * spread via active GE. Blueprint subclass sets the camera timeline curve.
 */
UCLASS()
class BRCOMBAT_API UBRGA_ADS : public UGameplayAbility
{
    GENERATED_BODY()

public:
    UBRGA_ADS();

    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData) override;

    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        bool bReplicateEndAbility, bool bWasCancelled) override;

    virtual void InputReleased(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo) override;

protected:
    /** Applied while ADS is active — reduces spread, slows movement */
    UPROPERTY(EditDefaultsOnly, Category="BR|Ability|ADS")
    TSubclassOf<UGameplayEffect> ADSEffect;

    /** Target FOV while ADS (scope zoom) — 0 = use weapon definition value */
    UPROPERTY(EditDefaultsOnly, Category="BR|Ability|ADS")
    float ADSFieldOfView = 45.f;

    /** Speed at which camera FOV interpolates */
    UPROPERTY(EditDefaultsOnly, Category="BR|Ability|ADS")
    float FOVInterpSpeed = 15.f;

    FActiveGameplayEffectHandle ADSEffectHandle;

private:
    void SetCameraFOV(float TargetFOV, const FGameplayAbilityActorInfo* ActorInfo);
};
