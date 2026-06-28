#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "BRCore/Interfaces/IBRDamageable.h"
#include "ABRCharacterBase.generated.h"

class UBRAbilitySystemComponent;
class UBRBaseAttributeSet;
class UBRCombatAttributeSet;
class UInventoryComponent;
class UWeaponComponent;
class UBRCharacterMovementComponent;
class UBRNetworkPredictionComponent;
class UGameplayEffect;
class UBRInputConfig;
class AWeaponBase;

/** Delegate broadcast when health reaches zero — UI and GameMode listen */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCharacterDied,
    ABRCharacterBase*, DeadCharacter,
    AActor*, Killer);

/** Delegate broadcast on attribute change — UI binds here, never polls */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAttributeChanged,
    float, NewValue,
    float, MaxValue);

/**
 * ABRCharacterBase
 * Root character class: owns GAS, inventory, weapon slot, and movement extension.
 * All combat state flows through GAS — nothing writes Health/Shield directly.
 */
UCLASS(Abstract, Config=Game)
class BRCHARACTER_API ABRCharacterBase : public ACharacter,
                                          public IAbilitySystemInterface,
                                          public IBRDamageable
{
    GENERATED_BODY()

public:
    ABRCharacterBase(const FObjectInitializer& ObjectInitializer);

    //~ IAbilitySystemInterface
    virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

    //~ IBRDamageable
    virtual void ApplyDamage(float DamageAmount, AActor* DamageCauser,
                             const FGameplayTagContainer& DamageTags) override;
    virtual bool IsAlive() const override;

    //~ AActor / ACharacter
    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void PossessedBy(AController* NewController) override;      // server
    virtual void OnRep_PlayerState() override;                          // client

    // ── Ability System ───────────────────────────────────────────────
    /** Grant startup abilities defined in the character data asset */
    void InitializeAbilities();

    /** Apply default attribute-initializing GameplayEffect */
    void InitializeAttributes();

    /** Remove all granted abilities on death/respawn */
    void ClearAbilities();

    // ── Combat API (called by GAS abilities, never directly) ─────────
    /** Called by GE execution when health hits 0 — server only */
    void HandleDeath(AActor* Killer);

    /** Broadcast when this character finishes dying (ragdoll settled) */
    UPROPERTY(BlueprintAssignable, Category="BR|Character")
    FOnCharacterDied OnCharacterDied;

    UPROPERTY(BlueprintAssignable, Category="BR|Character")
    FOnAttributeChanged OnHealthChanged;

    UPROPERTY(BlueprintAssignable, Category="BR|Character")
    FOnAttributeChanged OnShieldChanged;

    // ── Accessors ────────────────────────────────────────────────────
    UFUNCTION(BlueprintCallable, Category="BR|Character")
    UInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }

    UFUNCTION(BlueprintCallable, Category="BR|Character")
    UWeaponComponent* GetWeaponComponent() const { return WeaponComponent; }

    UFUNCTION(BlueprintCallable, Category="BR|Character")
    float GetHealth() const;

    UFUNCTION(BlueprintCallable, Category="BR|Character")
    float GetMaxHealth() const;

    UFUNCTION(BlueprintCallable, Category="BR|Character")
    float GetShield() const;

protected:
    // ── Components ───────────────────────────────────────────────────

    /** GAS component — owns all abilities, effects, and attributes */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="BR|AbilitySystem")
    TObjectPtr<UBRAbilitySystemComponent> AbilitySystemComponent;

    /** Base vitals: Health, Shield, Stamina, MoveSpeed */
    UPROPERTY()
    TObjectPtr<UBRBaseAttributeSet> BaseAttributeSet;

    /** Combat stats: Damage multipliers, range falloff */
    UPROPERTY()
    TObjectPtr<UBRCombatAttributeSet> CombatAttributeSet;

    /** Item slots, weight budget, pickup logic */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="BR|Inventory")
    TObjectPtr<UInventoryComponent> InventoryComponent;

    /** Equipped weapon proxy — routes fire/ADS/reload to GAS */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="BR|Combat")
    TObjectPtr<UWeaponComponent> WeaponComponent;

    /** Client-side move prediction buffer and server reconciliation */
    UPROPERTY(VisibleAnywhere, Category="BR|Network")
    TObjectPtr<UBRNetworkPredictionComponent> NetworkPredictionComponent;

    // ── GAS Bootstrap Data ───────────────────────────────────────────

    /** GE applied once at spawn to set base attribute values */
    UPROPERTY(EditDefaultsOnly, Category="BR|AbilitySystem")
    TSubclassOf<UGameplayEffect> DefaultAttributeEffect;

    /** Abilities granted at spawn (fire, reload, vault, parachute…) */
    UPROPERTY(EditDefaultsOnly, Category="BR|AbilitySystem")
    TArray<TSubclassOf<UGameplayAbility>> DefaultAbilities;

    // ── Replicated State ─────────────────────────────────────────────

    /** Replicated: drives ragdoll, HUD death screen, spectator pivot */
    UPROPERTY(ReplicatedUsing=OnRep_bIsDead, BlueprintReadOnly, Category="BR|Character")
    bool bIsDead = false;

    UFUNCTION()
    void OnRep_bIsDead();

    /** Currently equipped weapon actor — cosmetic replication for proxies */
    UPROPERTY(ReplicatedUsing=OnRep_EquippedWeapon, BlueprintReadOnly, Category="BR|Combat")
    TObjectPtr<AWeaponBase> EquippedWeapon;
    UFUNCTION()
    void OnRep_EquippedWeapon();

private:
    /** Wire GAS attribute change delegates to broadcast delegates */
    void BindAttributeDelegates();

    bool bAbilitiesInitialized = false;
};
