#include "Items/UBRItemInstance.h"

#include "Engine/AssetManager.h"
#include "BRCore/Data/BRItemDefinition.h"

bool UBRItemInstance::InitFromTag(const FGameplayTag& InItemTag)
{
    UAssetManager& AM = UAssetManager::Get();
    TArray<FPrimaryAssetId> Ids;
    AM.GetPrimaryAssetIdList(TEXT("ItemDefinition"), Ids);

    for (const FPrimaryAssetId& Id : Ids)
    {
        if (UBRItemDefinition* Def =
            Cast<UBRItemDefinition>(AM.GetPrimaryAssetObject(Id)))
        {
            if (Def->ItemTag == InItemTag)
            {
                Definition = Def;
                return true;
            }
        }
    }
    return false;
}

void UBRItemInstance::InitFromDefinition(UBRItemDefinition* InDefinition)
{
    Definition = InDefinition;
}

FGameplayTag UBRItemInstance::GetItemTag() const
{
    return Definition ? Definition->ItemTag : FGameplayTag();
}
