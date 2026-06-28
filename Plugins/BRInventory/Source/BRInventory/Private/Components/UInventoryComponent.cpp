#include "Components/UInventoryComponent.h"

#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

#include "Items/UBRItemInstance.h"
#include "Items/UBRWeaponInstance.h"
#include "BRCore/Data/BRItemDefinition.h"
#include "Actors/ABRPickupActor.h"

// ─────────────────────────────────────────────────────────────────────────────
UInventoryComponent::UInventoryComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

// ─────────────────────────────────────────────────────────────────────────────
bool UInventoryComponent::TryAddItem(UBRItemInstance* Item, int32 Quantity)
{
    if (!Item || Quantity <= 0) return false;
    if (!HasAuthority()) return false;  // inventory mutations server-only

    const UBRItemDefinition* Def = Item->GetDefinition();
    if (!Def) return false;

    // Check weight budget
    const float AddedWeight = Def->WeightKg * Quantity;
    if (CurrentWeightKg + AddedWeight > MaxWeightKg)
    {
        return false;
    }

    // Try to stack onto existing slot first
    const int32 StackSlot = FindStackableSlot(Item);
    if (StackSlot != INDEX_NONE)
    {
        FBRInventorySlot& Slot = Slots[StackSlot];
        const int32 MaxStack = Def->MaxStackSize;
        const int32 CanAdd   = MaxStack - Slot.StackCount;
        const int32 ToAdd    = FMath::Min(Quantity, CanAdd);

        Slot.StackCount += ToAdd;
        CurrentWeightKg += Def->WeightKg * ToAdd;

        OnItemAdded.Broadcast(Item, StackSlot);
        OnWeightChanged.Broadcast();
        return true;
    }

    // Find an empty slot
    const int32 EmptySlot = FindEmptySlot();
    if (EmptySlot == INDEX_NONE) return false;

    Slots[EmptySlot].Item       = Item;
    Slots[EmptySlot].StackCount = Quantity;
    CurrentWeightKg += AddedWeight;

    OnItemAdded.Broadcast(Item, EmptySlot);
    OnWeightChanged.Broadcast();
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
bool UInventoryComponent::TryRemoveItem(int32 SlotIndex, int32 Quantity,
                                         bool bSpawnPickup)
{
    if (!Slots.IsValidIndex(SlotIndex)) return false;
    if (Slots[SlotIndex].IsEmpty())     return false;
    if (!HasAuthority())                return false;

    FBRInventorySlot& Slot = Slots[SlotIndex];
    const int32 ToRemove   = FMath::Min(Quantity, Slot.StackCount);

    if (bSpawnPickup)
    {
        SpawnPickupActor(Slot.Item, ToRemove);
    }

    const UBRItemDefinition* Def = Slot.Item->GetDefinition();
    if (Def)
    {
        CurrentWeightKg -= Def->WeightKg * ToRemove;
        CurrentWeightKg  = FMath::Max(0.f, CurrentWeightKg);
    }

    Slot.StackCount -= ToRemove;
    if (Slot.StackCount <= 0)
    {
        UBRItemInstance* RemovedItem = Slot.Item;
        Slot.Item       = nullptr;
        Slot.StackCount = 0;
        OnItemRemoved.Broadcast(RemovedItem, SlotIndex);
    }

    OnWeightChanged.Broadcast();
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
void UInventoryComponent::DropAllItems()
{
    if (!HasAuthority()) return;

    for (int32 i = 0; i < Slots.Num(); ++i)
    {
        if (!Slots[i].IsEmpty())
        {
            TryRemoveItem(i, Slots[i].StackCount, true);
        }
    }

    for (TObjectPtr<UBRWeaponInstance>& WSlot : WeaponSlots)
    {
        if (WSlot)
        {
            SpawnPickupActor(WSlot, 1);
            WSlot = nullptr;
        }
    }

    RecalculateWeight();
}

// ─────────────────────────────────────────────────────────────────────────────
UBRWeaponInstance* UInventoryComponent::GetWeaponInSlot(int32 WeaponSlot) const
{
    return WeaponSlots.IsValidIndex(WeaponSlot)
        ? WeaponSlots[WeaponSlot].Get()
        : nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
bool UInventoryComponent::EquipWeaponToSlot(int32 InventorySlotIndex,
                                              int32 WeaponSlot)
{
    if (!HasAuthority()) return false;
    if (!WeaponSlots.IsValidIndex(WeaponSlot)) return false;
    if (!Slots.IsValidIndex(InventorySlotIndex)) return false;

    UBRWeaponInstance* WInstance =
        Cast<UBRWeaponInstance>(Slots[InventorySlotIndex].Item);
    if (!WInstance) return false;

    // Swap: if a weapon already exists in the slot, move it to inventory
    if (WeaponSlots[WeaponSlot])
    {
        TryAddItem(WeaponSlots[WeaponSlot], 1);
    }

    WeaponSlots[WeaponSlot] = WInstance;
    Slots[InventorySlotIndex].Item       = nullptr;
    Slots[InventorySlotIndex].StackCount = 0;

    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
int32 UInventoryComponent::GetAmmoForTag(const FGameplayTag& AmmoTag) const
{
    int32 Total = 0;
    for (const FBRInventorySlot& Slot : Slots)
    {
        if (Slot.IsEmpty()) continue;
        const UBRItemDefinition* Def = Slot.Item->GetDefinition();
        if (Def && Def->ItemTag == AmmoTag)
        {
            Total += Slot.StackCount;
        }
    }
    return Total;
}

// ─────────────────────────────────────────────────────────────────────────────
int32 UInventoryComponent::ConsumeAmmo(const FGameplayTag& AmmoTag, int32 Amount)
{
    if (!HasAuthority()) return 0;

    int32 Remaining = Amount;
    for (int32 i = 0; i < Slots.Num() && Remaining > 0; ++i)
    {
        if (Slots[i].IsEmpty()) continue;
        const UBRItemDefinition* Def = Slots[i].Item->GetDefinition();
        if (!Def || Def->ItemTag != AmmoTag) continue;

        const int32 Take = FMath::Min(Remaining, Slots[i].StackCount);
        TryRemoveItem(i, Take, false);
        Remaining -= Take;
    }
    return Amount - Remaining;  // actual consumed
}

// ─────────────────────────────────────────────────────────────────────────────
int32 UInventoryComponent::FindEmptySlot() const
{
    for (int32 i = 0; i < Slots.Num(); ++i)
    {
        if (Slots[i].IsEmpty()) return i;
    }
    return INDEX_NONE;
}

// ─────────────────────────────────────────────────────────────────────────────
int32 UInventoryComponent::FindStackableSlot(UBRItemInstance* Item) const
{
    if (!Item) return INDEX_NONE;
    const UBRItemDefinition* Def = Item->GetDefinition();
    if (!Def || Def->MaxStackSize <= 1) return INDEX_NONE;

    for (int32 i = 0; i < Slots.Num(); ++i)
    {
        if (Slots[i].IsEmpty()) continue;
        if (Slots[i].Item->GetDefinition() == Def &&
            Slots[i].StackCount < Def->MaxStackSize)
        {
            return i;
        }
    }
    return INDEX_NONE;
}

// ─────────────────────────────────────────────────────────────────────────────
void UInventoryComponent::RecalculateWeight()
{
    CurrentWeightKg = 0.f;
    for (const FBRInventorySlot& Slot : Slots)
    {
        if (Slot.IsEmpty()) continue;
        const UBRItemDefinition* Def = Slot.Item->GetDefinition();
        if (Def) CurrentWeightKg += Def->WeightKg * Slot.StackCount;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UInventoryComponent::SpawnPickupActor(UBRItemInstance* Item,
                                            int32 Quantity) const
{
    if (!Item || !GetWorld()) return;

    const FVector DropLocation = GetOwner()->GetActorLocation()
                                + GetOwner()->GetActorForwardVector() * 80.f
                                + FVector(0, 0, 20.f);

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    if (ABRPickupActor* Pickup = GetWorld()->SpawnActor<ABRPickupActor>(
        ABRPickupActor::StaticClass(), DropLocation, FRotator::ZeroRotator, Params))
    {
        Pickup->InitPickup(Item, Quantity);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UInventoryComponent::OnRep_Slots()
{
    // Rebuild weight cache on client after replication
    RecalculateWeight();
    OnWeightChanged.Broadcast();
}

void UInventoryComponent::OnRep_WeaponSlots()
{
    // UI binds to OnItemAdded/OnItemRemoved — weapon slot rep is cosmetic
}

// ─────────────────────────────────────────────────────────────────────────────
void UInventoryComponent::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME_CONDITION(UInventoryComponent, Slots,         COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UInventoryComponent, WeaponSlots,   COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UInventoryComponent, CurrentWeightKg, COND_OwnerOnly);
}
