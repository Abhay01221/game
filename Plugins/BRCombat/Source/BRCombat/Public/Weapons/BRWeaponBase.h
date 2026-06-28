#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BRCore/Interfaces/IBRInteractable.h"
#include "BRWeaponBase.generated.h"

class USkeletalMeshComponent;
class UBRWeaponDefinition;

/**
 * AWeaponBase
 * Spawnable weapon pickup actor and equipped weapon visual.
 * Logic lives in UWeaponComponent on the character — this is visual only.
 */
UCLASS()
class BRCOMBAT_API AWeaponBase : public AActor, public IBRInteractable
{
    GENERATED_BODY()
public:
    AWeaponBase();

    UFUNCTION(BlueprintPure, Category="BR|Weapon")
    USkeletalMeshComponent* GetWeaponMesh() const { return WeaponMesh; }

    UFUNCTION(BlueprintPure, Category="BR|Weapon")
    const UBRWeaponDefinition* GetWeaponDefinition() const { return WeaponDefinition; }

    //~ IBRInteractable
    virtual void OnInteract_Implementation(AActor* Interactor) override {}
    virtual bool CanInteract_Implementation(const AActor* Interactor) const override { return true; }
    virtual FText GetInteractPrompt_Implementation() const override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="BR|Weapon")
    TObjectPtr<USkeletalMeshComponent> WeaponMesh;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="BR|Weapon")
    TObjectPtr<UBRWeaponDefinition> WeaponDefinition;
};
