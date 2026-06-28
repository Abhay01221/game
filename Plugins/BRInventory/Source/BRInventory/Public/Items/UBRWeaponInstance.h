#pragma once

#include "CoreMinimal.h"
#include "Items/UBRItemInstance.h"
#include "Weapons/BRBallisticsTypes.h"
#include "UBRWeaponInstance.generated.h"

class UBRWeaponDefinition;

/**
 * UBRWeaponInstance
 * Runtime weapon state: current zero distance, attachment mods, wear.
 */
UCLASS(BlueprintType)
class BRINVENTORY_API UBRWeaponInstance : public UBRItemInstance
{
    GENERATED_BODY()
public:
    const UBRWeaponDefinition* GetDefinition() const;

    /** Aggregated attachment stat modifiers — rebuilt when attachments change */
    const TArray<FBRAttachmentStatMod>& GetAttachmentMods() const
    {
        return AttachmentMods;
    }

    void SetAttachmentMods(TArray<FBRAttachmentStatMod>&& Mods)
    {
        AttachmentMods = MoveTemp(Mods);
    }

private:
    TArray<FBRAttachmentStatMod> AttachmentMods;
};
