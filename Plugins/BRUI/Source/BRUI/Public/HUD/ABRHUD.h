#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ABRHUD.generated.h"

class UBRHUDWidget;
class UBRInventoryScreenWidget;
class ABRCharacterBase;

/**
 * ABRHUD
 * Thin HUD actor: creates the widget stack, routes character assignment.
 * All visual logic lives in UMG Blueprint subclasses of UBRHUDWidget.
 */
UCLASS()
class BRUI_API ABRHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;

    /** Called by PlayerController when possession changes */
    UFUNCTION(BlueprintCallable, Category="BR|HUD")
    void OnPawnChanged(ABRCharacterBase* NewCharacter);

    /** Toggle inventory screen on/off */
    UFUNCTION(BlueprintCallable, Category="BR|HUD")
    void ToggleInventory();

    UFUNCTION(BlueprintPure, Category="BR|HUD")
    UBRHUDWidget* GetHUDWidget() const { return HUDWidget; }

protected:
    /** Blueprint subclass sets this to the UMG-designed HUD */
    UPROPERTY(EditDefaultsOnly, Category="BR|HUD")
    TSubclassOf<UBRHUDWidget> HUDWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category="BR|HUD")
    TSubclassOf<UBRInventoryScreenWidget> InventoryWidgetClass;

private:
    UPROPERTY()
    TObjectPtr<UBRHUDWidget> HUDWidget;

    UPROPERTY()
    TObjectPtr<UBRInventoryScreenWidget> InventoryWidget;

    bool bInventoryOpen = false;
};
