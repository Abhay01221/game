#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "BRCore/Types/BRCoreTypes.h"
#include "BRGA_FireWeapon.generated.h"

class UWeaponComponent;
class UBRAntiCheatValidator;

/**
 * UBRGA_FireWeapon
 * Handles a single fire input — both hitscan and projectile modes.
 * Runs prediction on client; server re-validates via UBRAntiCheatValidator.
 * Full-auto: ability re-activates each frame while input held (via tag).
 */
UCLASS()
class BRCOMBAT_API UBRGA_FireWeapon : public UGameplayAbility
{
    GENERATED_BODY()

public:
    UBRGA_FireWeapon();

    virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayTagContainer* SourceTags,
        const FGameplayTagContainer* TargetTags,
        FGameplayTagContainer* OptionalRelevantTags) const override;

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
    // ── Server RPC — validates and applies damage ─────────────────────
    UFUNCTION(Server, Reliable)
    void Server_ValidateAndApplyHit(FBRClientHitResult HitResult);

    // ── Config ────────────────────────────────────────────────────────

    /** Cost GE: consumes one round from inventory */
    UPROPERTY(EditDefaultsOnly, Category="BR|Ability|Fire")
    TSubclassOf<UGameplayEffect> AmmoCostEffect;

    /** Applied on confirmed hit — drives health/shield reduction */
    UPROPERTY(EditDefaultsOnly, Category="BR|Ability|Fire")
    TSubclassOf<UGameplayEffect> DamageEffect;

    /** Tag added while trigger is held — queried for full-auto continuation */
    UPROPERTY(EditDefaultsOnly, Category="BR|Ability|Fire")
    FGameplayTag FiringStateTag;

    /** Gameplay Cue tag for muzzle flash + sound (clients cosmetic only) */
    UPROPERTY(EditDefaultsOnly, Category="BR|Ability|Fire")
    FGameplayTag MuzzleCueTag;

    bool bTriggerHeld = false;

private:
    void PerformFire(const FGameplayAbilityActorInfo* ActorInfo);
    FVector GetMuzzleLocation(const FGameplayAbilityActorInfo* ActorInfo) const;
    FVector GetAimDirection(const FGameplayAbilityActorInfo* ActorInfo) const;

    FTimerHandle FullAutoHandle;
};
