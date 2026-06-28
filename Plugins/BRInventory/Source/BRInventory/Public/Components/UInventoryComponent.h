#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "UInventoryComponent.generated.h"

class UBRItemInstance;
class UBRWeaponInstance;
class UBRItemDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemAdded,
    UBRItemInstance*, Item, int32, SlotIndex);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemRemoved,
    UBRItemInstance*, Item, int32, SlotIndex);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryWeightChanged);

/** Represents one inventory grid slot — may be empty */
USTRUCT(BlueprintType)
struct BRINVENTORY_API FBRInventorySlot
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    TObjectPtr<UBRItemInstance> Item = nullptr;

    UPROPERTY(BlueprintReadOnly)
    int32 StackCount = 0;

    bool IsEmpty() const { return Item == nullptr; }
};

/**
 * UInventoryComponent
 * Manages item slots, enforces weight budget, handles pickup/drop/swap.
 * Replicated owner-only — no other player can see your inventory.
 */
UCLASS(ClassGroup=(BR), meta=(BlueprintSpawnableComponent))
class BRINVENTORY_API UInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UInventoryComponent();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // ── Pickup / Drop ─────────────────────────────────────────────────
    /**
     * Attempt to add item to inventory.
     * Returns true if added; false if weight limit exceeded or slots full.
     */
    UFUNCTION(BlueprintCallable, Category="BR|Inventory")
    bool TryAddItem(UBRItemInstance* Item, int32 Quantity = 1);

    /**
     * Remove item from a slot and optionally spawn a pickup actor in the world.
     */
    UFUNCTION(BlueprintCallable, Category="BR|Inventory")
    bool TryRemoveItem(int32 SlotIndex, int32 Quantity = 1,
                       bool bSpawnPickup = true);

    /** Drop all items — called on character death */
    UFUNCTION(BlueprintCallable, Category="BR|Inventory")
    void DropAllItems();

    // ── Weapon Slots ─────────────────────────────────────────────────
    /** Returns weapon in primary/secondary/melee slot (0/1/2) */
    UFUNCTION(BlueprintCallable, Category="BR|Inventory")
    UBRWeaponInstance* GetWeaponInSlot(int32 WeaponSlot) const;

    /** Move a weapon from general inventory into a dedicated weapon slot */
    UFUNCTION(BlueprintCallable, Category="BR|Inventory")
    bool EquipWeaponToSlot(int32 InventorySlotIndex, int32 WeaponSlot);

    // ── Queries ───────────────────────────────────────────────────────
    UFUNCTION(BlueprintPure, Category="BR|Inventory")
    float GetCurrentWeight() const { return CurrentWeightKg; }

    UFUNCTION(BlueprintPure, Category="BR|Inventory")
    float GetMaxWeight() const     { return MaxWeightKg; }

    UFUNCTION(BlueprintPure, Category="BR|Inventory")
    bool IsOverweight() const      { return CurrentWeightKg > MaxWeightKg; }

    UFUNCTION(BlueprintPure, Category="BR|Inventory")
    int32 GetAmmoForTag(const FGameplayTag& AmmoTag) const;

    UFUNCTION(BlueprintPure, Category="BR|Inventory")
    int32 ConsumeAmmo(const FGameplayTag& AmmoTag, int32 Amount);

    UFUNCTION(BlueprintPure, Category="BR|Inventory")
    const TArray<FBRInventorySlot>& GetSlots() const { return Slots; }

    // ── Delegates ─────────────────────────────────────────────────────
    UPROPERTY(BlueprintAssignable, Category="BR|Inventory")
    FOnItemAdded OnItemAdded;

    UPROPERTY(BlueprintAssignable, Category="BR|Inventory")
    FOnItemRemoved OnItemRemoved;

    UPROPERTY(BlueprintAssignable, Category="BR|Inventory")
    FOnInventoryWeightChanged OnWeightChanged;

protected:
    /** Maximum carry weight in kg — can be modified by backpack item */
    UPROPERTY(EditDefaultsOnly, Category="BR|Inventory")
    float MaxWeightKg = 30.f;

    /** Total inventory grid size (not weight-based — PUBG-style slots) */
    UPROPERTY(EditDefaultsOnly, Category="BR|Inventory")
    int32 MaxSlots = 60;

    /** Dedicated weapon slots (Primary, Secondary, Melee = indices 0,1,2) */
    UPROPERTY(EditDefaultsOnly, Category="BR|Inventory")
    int32 MaxWeaponSlots = 3;

    // ── Replicated ────────────────────────────────────────────────────
    UPROPERTY(ReplicatedUsing=OnRep_Slots)
    TArray<FBRInventorySlot> Slots;

    /** Weapon-specific slots replicated separately for quick equip access */
    UPROPERTY(ReplicatedUsing=OnRep_WeaponSlots)
    TArray<TObjectPtr<UBRWeaponInstance>> WeaponSlots;

    UPROPERTY(Replicated)
    float CurrentWeightKg = 0.f;

    UFUNCTION()
    void OnRep_Slots();

    UFUNCTION()
    void OnRep_WeaponSlots();

private:
    int32 FindEmptySlot() const;
    int32 FindStackableSlot(UBRItemInstance* Item) const;
    void RecalculateWeight();
    void SpawnPickupActor(UBRItemInstance* Item, int32 Quantity) const;
};
