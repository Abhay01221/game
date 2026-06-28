#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "IBRInteractable.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class UBRInteractable : public UInterface { GENERATED_BODY() };

/** IBRInteractable — implemented by pickups, doors, vehicle entry triggers */
class BRCORE_API IBRInteractable
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="BR|Interact")
    void OnInteract(AActor* Interactor);

    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="BR|Interact")
    bool CanInteract(const AActor* Interactor) const;

    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="BR|Interact")
    FText GetInteractPrompt() const;
};
