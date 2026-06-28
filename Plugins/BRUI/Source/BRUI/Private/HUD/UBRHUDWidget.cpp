#include "HUD/UBRHUDWidget.h"

#include "BRCharacter/Character/ABRCharacterBase.h"
#include "BRCombat/Weapons/BRWeaponComponent.h"
#include "BRInventory/Components/UInventoryComponent.h"
#include "Game/ABRGameState.h"
#include "Kismet/GameplayStatics.h"

// ─────────────────────────────────────────────────────────────────────────────
void UBRHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();
    BindToGameState();
}

void UBRHUDWidget::NativeDestruct()
{
    UnbindAll();
    Super::NativeDestruct();
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRHUDWidget::InitializeForCharacter(ABRCharacterBase* InCharacter)
{
    if (TrackedCharacter == InCharacter) return;

    // Unbind from old character
    if (TrackedCharacter)
    {
        TrackedCharacter->OnHealthChanged.Remove(HealthHandle);
        TrackedCharacter->OnShieldChanged.Remove(ShieldHandle);

        if (UWeaponComponent* WC = TrackedCharacter->GetWeaponComponent())
        {
            WC->OnWeaponFired.Remove(AmmoHandle);
            WC->OnWeaponEquipped.Remove(WeaponHandle);
        }
        if (UInventoryComponent* IC = TrackedCharacter->GetInventoryComponent())
        {
            IC->OnWeightChanged.Remove(WeightHandle);
        }
        TrackedCharacter->OnCharacterDied.Remove(DeathHandle);
    }

    TrackedCharacter = InCharacter;

    if (InCharacter)
    {
        BindToCharacter(InCharacter);

        // Push initial values immediately so widgets aren't blank on spawn
        OnHealthChanged(InCharacter->GetHealth(), InCharacter->GetMaxHealth());
        OnShieldChanged(InCharacter->GetShield(), InCharacter->GetMaxHealth());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRHUDWidget::BindToCharacter(ABRCharacterBase* Character)
{
    // Health / Shield — delegate already declared with (float, float) signature
    HealthHandle = Character->OnHealthChanged.AddLambda(
        [this](float New, float Max) { OnHealthChanged(New, Max); });

    ShieldHandle = Character->OnShieldChanged.AddLambda(
        [this](float New, float Max) { OnShieldChanged(New, Max); });

    // Weapon — ammo and equip
    if (UWeaponComponent* WC = Character->GetWeaponComponent())
    {
        AmmoHandle = WC->OnWeaponFired.AddLambda(
            [this, WC](int32 Remaining)
            {
                OnAmmoChanged(Remaining, WC->GetReserveAmmo());
            });

        WeaponHandle = WC->OnWeaponEquipped.AddLambda(
            [this](UBRWeaponInstance* Instance)
            {
                OnWeaponEquipped(Instance);
            });
    }

    // Inventory weight
    if (UInventoryComponent* IC = Character->GetInventoryComponent())
    {
        WeightHandle = IC->OnWeightChanged.AddLambda(
            [this, IC]()
            {
                OnInventoryWeightChanged(IC->GetCurrentWeight(),
                                         IC->GetMaxWeight());
            });
    }

    // Death
    DeathHandle = Character->OnCharacterDied.AddLambda(
        [this](ABRCharacterBase* Dead, AActor* Killer)
        {
            // Only show death screen for the local player's character
            if (Dead == TrackedCharacter)
            {
                OnLocalPlayerDied(Cast<ABRCharacterBase>(Killer));
            }
        });
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRHUDWidget::BindToGameState()
{
    ABRGameState* GS = Cast<ABRGameState>(
        UGameplayStatics::GetGameState(this));
    if (!GS) return;

    GS_AliveHandle = GS->OnAliveCountChanged.AddLambda(
        [this](int32 Count) { OnAliveCountChanged(Count); });

    GS_MatchHandle = GS->OnMatchStateChanged.AddLambda(
        [this](EBRMatchState State) { OnMatchStateChanged(State); });

    GS_ZoneHandle = GS->OnZoneStateChanged.AddLambda(
        [this, GS](FVector Center, float Radius)
        {
            OnZoneUpdated(Center, Radius,
                GS->GetNextZoneCenter(),
                GS->GetNextZoneRadius());
        });

    GS_KillFeedHandle = GS->OnKillFeedUpdated.AddLambda(
        [this](const FBRKillFeedEntry& Entry) { OnKillFeedEntry(Entry); });
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRHUDWidget::UnbindAll()
{
    if (TrackedCharacter)
    {
        TrackedCharacter->OnHealthChanged.Remove(HealthHandle);
        TrackedCharacter->OnShieldChanged.Remove(ShieldHandle);
        TrackedCharacter->OnCharacterDied.Remove(DeathHandle);

        if (UWeaponComponent* WC = TrackedCharacter->GetWeaponComponent())
        {
            WC->OnWeaponFired.Remove(AmmoHandle);
            WC->OnWeaponEquipped.Remove(WeaponHandle);
        }
        if (UInventoryComponent* IC = TrackedCharacter->GetInventoryComponent())
        {
            IC->OnWeightChanged.Remove(WeightHandle);
        }
    }

    if (ABRGameState* GS = Cast<ABRGameState>(
        UGameplayStatics::GetGameState(this)))
    {
        GS->OnAliveCountChanged.Remove(GS_AliveHandle);
        GS->OnMatchStateChanged.Remove(GS_MatchHandle);
        GS->OnZoneStateChanged.Remove(GS_ZoneHandle);
        GS->OnKillFeedUpdated.Remove(GS_KillFeedHandle);
    }
}
