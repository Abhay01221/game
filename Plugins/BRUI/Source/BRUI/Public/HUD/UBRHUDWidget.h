#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "UBRHUDWidget.generated.h"

class ABRCharacterBase;
class ABRGameState;
class UBRAbilitySystemComponent;

/**
 * UBRHUDWidget
 * Root HUD widget — binds exclusively to C++ delegates on BeginPlay.
 * Zero polling: every value change is event-driven.
 * Blueprint subclass lays out UMG visuals; C++ owns all data binding.
 */
UCLASS(Abstract)
class BRUI_API UBRHUDWidget : public UCommonActivatableWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    /** Called by ABRHUD when the owning character is set/changed */
    UFUNCTION(BlueprintCallable, Category="BR|HUD")
    void InitializeForCharacter(ABRCharacterBase* InCharacter);

    // ── Blueprint implementable events ────────────────────────────────
    // These fire from C++ delegate bindings — BP just handles visuals.

    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnHealthChanged(float NewHealth, float MaxHealth);

    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnShieldChanged(float NewShield, float MaxShield);

    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnAmmoChanged(int32 CurrentAmmo, int32 ReserveAmmo);

    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnWeaponEquipped(UBRWeaponInstance* NewWeapon);

    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnAliveCountChanged(int32 NewCount);

    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnMatchStateChanged(EBRMatchState NewState);

    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnZoneUpdated(FVector ZoneCenter, float ZoneRadius,
                       FVector NextCenter, float NextRadius);

    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnKillFeedEntry(const FBRKillFeedEntry& Entry);

    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnInventoryWeightChanged(float CurrentWeight, float MaxWeight);

    /** Fired when the local player is killed — BP shows death screen */
    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnLocalPlayerDied(ABRCharacterBase* Killer);

    /** Fired when a kill is confirmed — BP shows kill notification */
    UFUNCTION(BlueprintImplementableEvent, Category="BR|HUD")
    void OnKillConfirmed(ABRCharacterBase* Victim);

protected:
    UPROPERTY(BlueprintReadOnly, Category="BR|HUD")
    TObjectPtr<ABRCharacterBase> TrackedCharacter;

private:
    // ── Delegate handle storage — needed for clean unbind ────────────
    FDelegateHandle HealthHandle;
    FDelegateHandle ShieldHandle;
    FDelegateHandle AmmoHandle;
    FDelegateHandle WeaponHandle;
    FDelegateHandle WeightHandle;
    FDelegateHandle DeathHandle;

    FDelegateHandle GS_AliveHandle;
    FDelegateHandle GS_MatchHandle;
    FDelegateHandle GS_ZoneHandle;
    FDelegateHandle GS_KillFeedHandle;

    void BindToCharacter(ABRCharacterBase* Character);
    void BindToGameState();
    void UnbindAll();
};
