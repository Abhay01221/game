#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "BRCore/Interfaces/IBRDamageable.h"
#include "ABRVehicleBase.generated.h"

class UChaosWheeledVehicleMovementComponent;
class UBRVehicleSeatComponent;
class ABRCharacterBase;
class UBRVehicleDefinition;
class UHealthComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnVehicleOccupantChanged,
    ABRCharacterBase*, Character, int32, SeatIndex);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVehicleDestroyed,
    ABRVehicleBase*, Vehicle);

/**
 * ABRVehicleBase
 * Chaos-physics driven vehicle: manages seat occupancy, structural damage,
 * and entry/exit interactions for all vehicle types.
 */
UCLASS(Abstract)
class BRVEHICLES_API ABRVehicleBase : public AWheeledVehiclePawn,
                                       public IBRDamageable
{
    GENERATED_BODY()

public:
    ABRVehicleBase(const FObjectInitializer& ObjectInitializer);

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    //~ IBRDamageable
    virtual void ApplyDamage(float DamageAmount, AActor* DamageCauser,
                             const FGameplayTagContainer& DamageTags) override;
    virtual bool IsAlive() const override;

    // ── Entry / Exit ──────────────────────────────────────────────────
    /**
     * Attempt to have a character enter a seat.
     * Returns the seat index they entered, or -1 on failure.
     */
    UFUNCTION(BlueprintCallable, Category="BR|Vehicle")
    int32 TryEnterVehicle(ABRCharacterBase* Character);

    /** Eject a character from their current seat */
    UFUNCTION(BlueprintCallable, Category="BR|Vehicle")
    void ExitVehicle(ABRCharacterBase* Character);

    /** Force-eject everyone (explosion, destruction) */
    UFUNCTION(BlueprintCallable, Category="BR|Vehicle")
    void EjectAllOccupants();

    // ── Queries ───────────────────────────────────────────────────────
    UFUNCTION(BlueprintPure, Category="BR|Vehicle")
    bool HasDriver() const;

    UFUNCTION(BlueprintPure, Category="BR|Vehicle")
    ABRCharacterBase* GetDriver() const;

    UFUNCTION(BlueprintPure, Category="BR|Vehicle")
    bool IsSeatOccupied(int32 SeatIndex) const;

    UFUNCTION(BlueprintPure, Category="BR|Vehicle")
    float GetCurrentHealth() const { return CurrentHealth; }

    UFUNCTION(BlueprintPure, Category="BR|Vehicle")
    float GetMaxHealth() const;

    UFUNCTION(BlueprintPure, Category="BR|Vehicle")
    bool IsDestroyed() const { return bIsDestroyed; }

    // ── Delegates ─────────────────────────────────────────────────────
    UPROPERTY(BlueprintAssignable, Category="BR|Vehicle")
    FOnVehicleOccupantChanged OnOccupantEntered;

    UPROPERTY(BlueprintAssignable, Category="BR|Vehicle")
    FOnVehicleOccupantChanged OnOccupantExited;

    UPROPERTY(BlueprintAssignable, Category="BR|Vehicle")
    FOnVehicleDestroyed OnVehicleDestroyed;

protected:
    // ── Config ────────────────────────────────────────────────────────
    UPROPERTY(EditDefaultsOnly, Category="BR|Vehicle")
    TObjectPtr<UBRVehicleDefinition> VehicleDefinition;

    /** Number of seats including driver */
    UPROPERTY(EditDefaultsOnly, Category="BR|Vehicle")
    int32 SeatCount = 4;

    /** Maximum structural health */
    UPROPERTY(EditDefaultsOnly, Category="BR|Vehicle")
    float MaxHealthPoints = 1000.f;

    /** Speed at which collision damage is applied (cm/s) */
    UPROPERTY(EditDefaultsOnly, Category="BR|Vehicle")
    float CollisionDamageThresholdSpeed = 1000.f;

    /** Damage multiplier for explosion radius from destroyed vehicle */
    UPROPERTY(EditDefaultsOnly, Category="BR|Vehicle")
    float ExplosionDamageRadius = 600.f;

    UPROPERTY(EditDefaultsOnly, Category="BR|Vehicle")
    float ExplosionDamage = 200.f;

    // ── Components ────────────────────────────────────────────────────
    UPROPERTY(VisibleAnywhere, Category="BR|Vehicle")
    TObjectPtr<UBRVehicleSeatComponent> SeatComponent;

    // ── Replicated ────────────────────────────────────────────────────
    UPROPERTY(ReplicatedUsing=OnRep_CurrentHealth)
    float CurrentHealth = 0.f;

    UPROPERTY(ReplicatedUsing=OnRep_bIsDestroyed)
    bool bIsDestroyed = false;

    /** Replicated occupant list — needed for UI and damage routing */
    UPROPERTY(ReplicatedUsing=OnRep_Occupants)
    TArray<TObjectPtr<ABRCharacterBase>> Occupants;

    UFUNCTION()
    void OnRep_CurrentHealth();

    UFUNCTION()
    void OnRep_bIsDestroyed();

    UFUNCTION()
    void OnRep_Occupants();

    // ── Destruction ───────────────────────────────────────────────────
    virtual void HandleDestruction();
    virtual void PlayDestructionEffects();  // override in subclasses for VFX

    // ── Chaos collision callback ──────────────────────────────────────
    UFUNCTION()
    virtual void OnVehicleHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
                               UPrimitiveComponent* OtherComp,
                               FVector NormalImpulse, const FHitResult& Hit);

    // ── Subclass tuning hooks ─────────────────────────────────────────
    /** Called once on BeginPlay to configure Chaos vehicle params */
    virtual void ConfigureChaosVehicle() {}
};
