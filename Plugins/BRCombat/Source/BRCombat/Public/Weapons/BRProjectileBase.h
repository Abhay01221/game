#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Weapons/BRBallisticsTypes.h"
#include "BRProjectileBase.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UBRAbilitySystemComponent;

/**
 * ABRProjectileBase
 * Server-spawned physics projectile for snipers and throwables.
 * Damage applied via GAS event on impact.
 */
UCLASS()
class BRCOMBAT_API ABRProjectileBase : public AActor
{
    GENERATED_BODY()
public:
    ABRProjectileBase();

    void InitProjectile(float InDamage, const FBRBallisticsConfig& InConfig,
                        UBRAbilitySystemComponent* InInstigatorASC);

protected:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USphereComponent> CollisionComp;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

    float Damage = 40.f;
    FBRBallisticsConfig BallisticsConfig;

    UPROPERTY()
    TObjectPtr<UBRAbilitySystemComponent> InstigatorASC;

    UFUNCTION()
    void OnProjectileHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
                         UPrimitiveComponent* OtherComp,
                         FVector NormalImpulse, const FHitResult& Hit);
};
