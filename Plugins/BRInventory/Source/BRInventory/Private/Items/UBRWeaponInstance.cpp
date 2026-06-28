#include "Items/UBRWeaponInstance.h"
#include "BRCombat/Data/BRWeaponDefinition.h"

const UBRWeaponDefinition* UBRWeaponInstance::GetDefinition() const
{
    return Cast<UBRWeaponDefinition>(Definition);
}
