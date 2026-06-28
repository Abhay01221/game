#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Weapons/BRBallisticsTypes.h"
#include "BRWeaponComponent.generated.h"

class UBRWeaponDefinition;
class UBRWeaponInstance;
class ABRProjectileBase;
class UCurveFloat;
class UBRAbilitySystemComponent;
class USkeletalMeshComponent;
class AWeaponBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeaponFired, int32, RemainingAmmo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponReloaded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeaponEquipped, UBRWeaponInstance*, Instance);

/**
 * UWeaponComponent
 * Manages the currently equipped weapon: fire dispatch, recoil accumulation,
 * spread, attachment stat aggregation, and ammo state.
 * All actual damage routing happens through GAS ability UBRGA_FireWeapon.
 */
UCLASS(ClassGroup=(BR), meta=(BlueprintSpawnableComponent))
class BRCOMBAT_API UWeaponComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UWeaponComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
                               FActorComponentTickFunction* ThisTickFunction) override;
    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // ── Equip / Unequip ───────────────────────────────────────────────
    /** Called by inventory when player swaps weapon slot */
    UFUNCTION(BlueprintCallable, Category="BR|Weapon")
    void EquipWeapon(UBRWeaponInstance* InInstance);

    UFUNCTION(BlueprintCallable, Category="BR|Weapon")
    void UnequipWeapon();

    // ── Fire ──────────────────────────────────────────────────────────
    /**
     * Called each frame while fire input held (full-auto) or once (semi).
     * Returns false if weapon cannot fire (empty, not ready, no weapon).
     * Actual trace/projectile spawned by UBRGA_FireWeapon via GAS.
     */
    UFUNCTION(BlueprintCallable, Category="BR|Weapon")
    bool TryFire(const FVector& MuzzleLocation, const FVector& AimDirection);

    /** Called by GAS ability to perform the server-authoritative trace */
    void PerformHitscan(const FVector& Start, const FVector& Direction,
                        UBRAbilitySystemComponent* InstigatorASC);

    /** Called by GAS ability to spawn projectile (sniper, throwables) */
    void SpawnProjectile(const FVector& MuzzleLocation,
                         const FVector& Direction,
                         UBRAbilitySystemComponent* InstigatorASC);

    // ── Reload ────────────────────────────────────────────────────────
    UFUNCTION(BlueprintCallable, Category="BR|Weapon")
    bool TryReload();

    /** Called at anim notify — swaps mag ammo from inventory reserves */
    void CommitReload();

    // ── ADS ───────────────────────────────────────────────────────────
    void BeginADS();
    void EndADS();
    bool IsADS() const { return bIsADS; }

    // ── Recoil ────────────────────────────────────────────────────────
    /** Returns current recoil delta for this shot index — drives camera kick */
    FVector2D GetRecoilDelta() const;

    /** Called on release / after burst to lerp back to center */
    void BeginRecoilRecovery();

    // ── Attachments ───────────────────────────────────────────────────
    /** Re-aggregate all attachment stat modifiers into CachedStats */
    void RebuildAttachmentStats();

    /** Current spread angle in degrees (base + attachment mods + ADS factor) */
    float GetCurrentSpread() const;

    // ── Accessors ─────────────────────────────────────────────────────
    UFUNCTION(BlueprintPure, Category="BR|Weapon")
    int32 GetCurrentAmmo() const { return CurrentAmmo; }

    UFUNCTION(BlueprintPure, Category="BR|Weapon")
    int32 GetReserveAmmo() const { return ReserveAmmo; }

    UFUNCTION(BlueprintPure, Category="BR|Weapon")
    UBRWeaponInstance* GetCurrentInstance() const { return CurrentInstance; }

    UFUNCTION(BlueprintPure, Category="BR|Weapon")
    const UBRWeaponDefinition* GetWeaponDefinition() const;

    /** Expose cached stats for GAS abilities to read damage value */
    const FBRWeaponCachedStats& GetCurrentCachedStats() const { return CachedStats; }

    /** Returns weapon's skeletal mesh component for IK and socket queries */
    USkeletalMeshComponent* GetWeaponMeshComponent() const;  

    // ── Delegates ─────────────────────────────────────────────────────
    UPROPERTY(BlueprintAssignable, Category="BR|Weapon")
    FOnWeaponFired OnWeaponFired;

    UPROPERTY(BlueprintAssignable, Category="BR|Weapon")
    FOnWeaponReloaded OnWeaponReloaded;

    UPROPERTY(BlueprintAssignable, Category="BR|Weapon")
    FOnWeaponEquipped OnWeaponEquipped;

protected:
    // ── Replicated state ──────────────────────────────────────────────
    UPROPERTY(ReplicatedUsing=OnRep_CurrentAmmo)
    int32 CurrentAmmo = 0;

    UPROPERTY(Replicated)
    int32 ReserveAmmo = 0;

    UPROPERTY(ReplicatedUsing=OnRep_CurrentInstance)
    TObjectPtr<UBRWeaponInstance> CurrentInstance;

    UFUNCTION()
    void OnRep_CurrentAmmo();

    UFUNCTION()
    void OnRep_CurrentInstance();

    // ── Local state (not replicated) ──────────────────────────────────
    bool bIsADS          = false;
    int32 ShotCounter    = 0;   // tracks recoil curve position
    float FireCooldown   = 0.f;
    float RecoilRecoveryTimer = 0.f;

    /** Aggregated stats from all equipped attachments */
    FBRWeaponCachedStats CachedStats;

private:
    float GetFireInterval() const;
    bool  IsReadyToFire() const;
    void  ConsumeSingleRound();

    /** Apply bullet drop and wind to a direction vector */
    FVector ApplyBallistics(const FVector& RawDirection,
                             float Distance) const;
};
