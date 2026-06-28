#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "IBRDamageable.generated.h"

UINTERFACE(MinimalAPI, NotBlueprintable)
class UBRDamageable : public UInterface { GENERATED_BODY() };

/**
 * IBRDamageable
 * Implemented by any actor that can receive gameplay damage.
 * Keeps damage routing decoupled from concrete character types.
 */
class BRCORE_API IBRDamageable
{
    GENERATED_BODY()
public:
    virtual void ApplyDamage(float DamageAmount, AActor* DamageCauser,
                             const FGameplayTagContainer& DamageTags) = 0;
    virtual bool IsAlive() const = 0;
};
