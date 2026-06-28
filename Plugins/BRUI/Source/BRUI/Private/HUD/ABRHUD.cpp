#include "HUD/ABRHUD.h"

#include "Blueprint/UserWidget.h"
#include "HUD/UBRHUDWidget.h"
#include "Inventory/UBRInventoryScreenWidget.h"
#include "BRCharacter/Character/ABRCharacterBase.h"

// ─────────────────────────────────────────────────────────────────────────────
void ABRHUD::BeginPlay()
{
    Super::BeginPlay();

    APlayerController* PC = GetOwningPlayerController();
    if (!PC) return;

    // Create and add HUD to viewport
    if (HUDWidgetClass)
    {
        HUDWidget = CreateWidget<UBRHUDWidget>(PC, HUDWidgetClass);
        if (HUDWidget)
        {
            HUDWidget->AddToViewport(0);  // ZOrder 0 = always behind menus
            HUDWidget->ActivateWidget();
        }
    }

    // Create inventory screen but keep it hidden until toggled
    if (InventoryWidgetClass)
    {
        InventoryWidget = CreateWidget<UBRInventoryScreenWidget>(
            PC, InventoryWidgetClass);
        if (InventoryWidget)
        {
            InventoryWidget->AddToViewport(1);
            InventoryWidget->DeactivateWidget();
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRHUD::OnPawnChanged(ABRCharacterBase* NewCharacter)
{
    if (HUDWidget)
    {
        HUDWidget->InitializeForCharacter(NewCharacter);
    }
    if (InventoryWidget)
    {
        InventoryWidget->InitializeForCharacter(NewCharacter);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRHUD::ToggleInventory()
{
    if (!InventoryWidget) return;

    bInventoryOpen = !bInventoryOpen;

    if (bInventoryOpen)
    {
        InventoryWidget->ActivateWidget();

        // Switch input mode: game+UI so cursor appears without losing movement
        if (APlayerController* PC = GetOwningPlayerController())
        {
            FInputModeGameAndUI InputMode;
            InputMode.SetHideCursorDuringCapture(false);
            PC->SetInputMode(InputMode);
            PC->SetShowMouseCursor(true);
        }
    }
    else
    {
        InventoryWidget->DeactivateWidget();

        if (APlayerController* PC = GetOwningPlayerController())
        {
            PC->SetInputMode(FInputModeGameOnly());
            PC->SetShowMouseCursor(false);
        }
    }
}
