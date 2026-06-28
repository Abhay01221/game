#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BRCore/Interfaces/IBRInteractable.h"
#include "ABRPickupActor.generated.h"

class UBRItemInstance;
class USphereComponent;
class UStaticMeshComponent;

/**
 * ABRPickupActor
 * Replicated world item that players interact with to add to inventory.
 */
UCLASS()
class BRINVENTORY_API ABRPickupActor : public AActor, public IBRInteractable
{
    GENERATED_BODY()
public:
    ABRPickupActor();

    /** Set item and quantity — called by ULootSpawnSubsystem and DropAll */
    UFUNCTION(BlueprintCallable, Category="BR|Pickup")
    void InitPickup(UBRItemInstance* InItem, int32 InQuantity);

    //~ IBRInteractable
    virtual void OnInteract_Implementation(AActor* Interactor) override;
    virtual bool CanInteract_Implementation(const AActor* Interactor) const override;
    virtual FText GetInteractPrompt_Implementation() const override;

    UFUNCTION(BlueprintPure, Category="BR|Pickup")
    UBRItemInstance* GetItem() const { return Item; }

    UFUNCTION(BlueprintPure, Category="BR|Pickup")
    int32 GetQuantity() const { return Quantity; }

protected:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USphereComponent> CollisionSphere;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Mesh;

    UPROPERTY(Replicated)
    TObjectPtr<UBRItemInstance> Item;

    UPROPERTY(Replicated)
    int32 Quantity = 1;

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
