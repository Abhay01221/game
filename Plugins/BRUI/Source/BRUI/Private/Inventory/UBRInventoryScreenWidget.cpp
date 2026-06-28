#include "Inventory/UBRInventoryScreenWidget.h"
#include "BRCharacter/Character/ABRCharacterBase.h"

void UBRInventoryScreenWidget::InitializeForCharacter(ABRCharacterBase* InCharacter)
{
    TrackedCharacter = InCharacter;
    OnInventoryRefreshed();
}
