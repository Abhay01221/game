#include "Actors/ABRPickupActor.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"

#include "Items/UBRItemInstance.h"
#include "BRCore/Data/BRItemDefinition.h"
#include "Components/UInventoryComponent.h"
#include "BRCharacter/Character/ABRCharacterBase.h"

ABRPickupActor::ABRPickupActor()
{
    bReplicates = true;

    CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
    CollisionSphere->SetSphereRadius(60.f);
    CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
    SetRootComponent(CollisionSphere);

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(CollisionSphere);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABRPickupActor::InitPickup(UBRItemInstance* InItem, int32 InQuantity)
{
    Item     = InItem;
    Quantity = InQuantity;
}

void ABRPickupActor::OnInteract_Implementation(AActor* Interactor)
{
    if (!HasAuthority() || !Item || !Interactor) return;

    if (ABRCharacterBase* Char = Cast<ABRCharacterBase>(Interactor))
    {
        if (UInventoryComponent* IC = Char->GetInventoryComponent())
        {
            if (IC->TryAddItem(Item, Quantity))
            {
                Destroy();
            }
        }
    }
}

bool ABRPickupActor::CanInteract_Implementation(const AActor* Interactor) const
{
    return Item != nullptr && Quantity > 0;
}

FText ABRPickupActor::GetInteractPrompt_Implementation() const
{
    if (Item && Item->GetDefinition())
    {
        return FText::Format(
            NSLOCTEXT("BR","PickupPrompt","Pick up {0}"),
            Item->GetDefinition()->DisplayName);
    }
    return NSLOCTEXT("BR","PickupDefault","Pick up item");
}

void ABRPickupActor::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ABRPickupActor, Item);
    DOREPLIFETIME(ABRPickupActor, Quantity);
}
