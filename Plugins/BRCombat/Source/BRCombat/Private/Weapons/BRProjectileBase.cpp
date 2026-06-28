#include "Weapons/BRProjectileBase.h"

#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "AbilitySystemBlueprintLibrary.h"

#include "BRCharacter/AbilitySystem/UBRAbilitySystemComponent.h"
#include "BRCore/Types/BRNetTypes.h"
#include "BRCore/Interfaces/IBRDamageable.h"

ABRProjectileBase::ABRProjectileBase()
{
    bReplicates = true;
    SetReplicateMovement(true);

    CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
    CollisionComp->SetSphereRadius(5.f);
    CollisionComp->SetCollisionProfileName(TEXT("Projectile"));
    SetRootComponent(CollisionComp);
    CollisionComp->OnComponentHit.AddDynamic(
        this, &ABRProjectileBase::OnProjectileHit);

    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(
        TEXT("ProjectileMovement"));
    ProjectileMovement->InitialSpeed          = 90000.f;
    ProjectileMovement->MaxSpeed              = 90000.f;
    ProjectileMovement->bRotationFollowsVelocity = true;
    ProjectileMovement->bShouldBounce         = false;
    ProjectileMovement->ProjectileGravityScale = 1.f;
}

void ABRProjectileBase::InitProjectile(float InDamage,
    const FBRBallisticsConfig& InConfig,
    UBRAbilitySystemComponent* InInstigatorASC)
{
    Damage         = InDamage;
    BallisticsConfig = InConfig;
    InstigatorASC  = InInstigatorASC;

    ProjectileMovement->InitialSpeed = InConfig.MuzzleVelocity;
    ProjectileMovement->MaxSpeed     = InConfig.MuzzleVelocity;
}

void ABRProjectileBase::OnProjectileHit(UPrimitiveComponent* HitComp,
    AActor* OtherActor, UPrimitiveComponent* OtherComp,
    FVector NormalImpulse, const FHitResult& Hit)
{
    if (!HasAuthority() || !OtherActor) return;

    if (IBRDamageable* Target = Cast<IBRDamageable>(OtherActor))
    {
        FGameplayTagContainer Tags;
        Tags.AddTag(TAG_Damage_Weapon);
        Target->ApplyDamage(Damage, GetOwner(), Tags);
    }

    Destroy();
}
