#include "Weapons/BRWeaponBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/BRWeaponDefinition.h"

AWeaponBase::AWeaponBase()
{
    bReplicates = true;
    WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
    SetRootComponent(WeaponMesh);
}

FText AWeaponBase::GetInteractPrompt_Implementation() const
{
    return NSLOCTEXT("BR","WeaponPickup","Pick up weapon");
}
