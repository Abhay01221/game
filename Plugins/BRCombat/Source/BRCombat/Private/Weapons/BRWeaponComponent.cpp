#include "Weapons/BRWeaponComponent.h"

#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Curves/CurveFloat.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"

#include "Data/BRWeaponDefinition.h"
#include "Weapons/BRWeaponBase.h"
#include "BRInventory/Items/UBRWeaponInstance.h"
#include "BRCharacter/AbilitySystem/UBRAbilitySystemComponent.h"
#include "BRCore/Types/BRNetTypes.h"
#include "BRCore/Interfaces/IBRDamageable.h"

// ─────────────────────────────────────────────────────────────────────────────
UWeaponComponent::UWeaponComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    SetIsReplicatedByDefault(true);
}

// ─────────────────────────────────────────────────────────────────────────────
void UWeaponComponent::BeginPlay()
{
    Super::BeginPlay();
}

// ─────────────────────────────────────────────────────────────────────────────
void UWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // Cool down fire rate timer
    if (FireCooldown > 0.f)
    {
        FireCooldown -= DeltaTime;
    }

    // Recoil recovery — lerp ShotCounter back toward 0
    if (RecoilRecoveryTimer > 0.f)
    {
        RecoilRecoveryTimer -= DeltaTime;
        const float RecoveryAlpha = 1.f - FMath::Clamp(
            RecoilRecoveryTimer / 0.3f, 0.f, 1.f);
        ShotCounter = FMath::Lerp(ShotCounter, 0, RecoveryAlpha * DeltaTime * 5.f);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UWeaponComponent::EquipWeapon(UBRWeaponInstance* InInstance)
{
    if (!InInstance) return;

    CurrentInstance = InInstance;
    RebuildAttachmentStats();

    const UBRWeaponDefinition* Def = GetWeaponDefinition();
    if (Def)
    {
        CurrentAmmo  = Def->MagSize + CachedStats.MagSizeBonus;
        ReserveAmmo  = Def->MaxAmmo;
        ShotCounter  = 0;
        FireCooldown = 0.f;
    }

    OnWeaponEquipped.Broadcast(InInstance);
}

// ─────────────────────────────────────────────────────────────────────────────
void UWeaponComponent::UnequipWeapon()
{
    CurrentInstance = nullptr;
    ShotCounter     = 0;
    bIsADS          = false;
}

// ─────────────────────────────────────────────────────────────────────────────
bool UWeaponComponent::TryFire(const FVector& MuzzleLocation,
                                const FVector& AimDirection)
{
    if (!IsReadyToFire()) return false;

    const UBRWeaponDefinition* Def = GetWeaponDefinition();
    if (!Def) return false;

    ConsumeSingleRound();

    // Set cooldown based on fire rate (RPM -> seconds per shot)
    FireCooldown = GetFireInterval();

    // Kick recoil
    ++ShotCounter;
    RecoilRecoveryTimer = 0.f;  // reset recovery while firing

    OnWeaponFired.Broadcast(CurrentAmmo);

    // Dispatch to correct fire type — GAS ability decides hitscan vs projectile
    if (Def->BallisticsConfig.FireType == EFireType::Hitscan)
    {
        // Apply spread cone inline — random unit vector within half-angle cone
        const float SpreadRad = FMath::DegreesToRadians(GetCurrentSpread() * 0.5f);
        const FVector SpreadDir = FMath::VRandCone(AimDirection, SpreadRad);
        (void)SpreadDir; // GAS ability calls PerformHitscan with the spread dir
    }

    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
void UWeaponComponent::PerformHitscan(const FVector& Start,
    const FVector& Direction,
    UBRAbilitySystemComponent* InstigatorASC)
{
    // SERVER ONLY — called from UBRGA_FireWeapon after server validates
    check(GetOwner() && GetOwner()->HasAuthority());

    const UBRWeaponDefinition* Def = GetWeaponDefinition();
    if (!Def) return;

    const float MaxRange = Def->BallisticsConfig.MaxRange;
    const FVector End    = Start + Direction.GetSafeNormal() * MaxRange;

    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(GetOwner());
    Params.bTraceComplex = true;
    Params.bReturnPhysicalMaterial = true;

    int32 PenetrationsRemaining = Def->BallisticsConfig.MaxPenetrations;
    float DamageMultiplier      = 1.f;
    FVector TraceStart          = Start;

    while (PenetrationsRemaining > 0)
    {
        const bool bHit = GetWorld()->LineTraceSingleByChannel(
            Hit, TraceStart, End, ECC_GameTraceChannel1, Params);

#if WITH_EDITOR
        DrawDebugLine(GetWorld(), TraceStart, bHit ? Hit.Location : End,
                      FColor::Red, false, 0.1f);
#endif

        if (!bHit) break;

        // Apply damage via GAS event
        if (IBRDamageable* Damageable =
            Cast<IBRDamageable>(Hit.GetActor()))
        {
            const float FinalDamage = CachedStats.EffectiveDamage
                                    * DamageMultiplier
                                    * (HitComp && (Hit.BoneName == TEXT("head") ||
                                       Hit.BoneName == TEXT("neck_01")) ? 2.f : 1.f);

            FGameplayEventData Payload;
            Payload.Instigator      = GetOwner();
            Payload.Target          = Hit.GetActor();
            Payload.EventMagnitude  = FinalDamage;
            Payload.TargetTags.AddTag(FBRGameplayTags::Get().Event_Damage_Apply);

            UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
                Hit.GetActor(),
                FBRGameplayTags::Get().Event_Damage_Apply,
                Payload);
        }

        // Penetration: continue trace from impact point
        --PenetrationsRemaining;
        DamageMultiplier *= Def->BallisticsConfig.PenetrationDamageRetention;
        TraceStart = Hit.Location + Direction * 1.f; // step past surface
        Params.AddIgnoredActor(Hit.GetActor());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UWeaponComponent::SpawnProjectile(const FVector& MuzzleLocation,
    const FVector& Direction,
    UBRAbilitySystemComponent* InstigatorASC)
{
    check(GetOwner() && GetOwner()->HasAuthority());

    const UBRWeaponDefinition* Def = GetWeaponDefinition();
    if (!Def || !Def->ProjectileClass) return;

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner    = GetOwner();
    SpawnParams.Instigator = Cast<APawn>(GetOwner());
    SpawnParams.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    const FRotator SpawnRotation = Direction.Rotation();
    ABRProjectileBase* Proj = GetWorld()->SpawnActor<ABRProjectileBase>(
        Def->ProjectileClass,
        MuzzleLocation,
        SpawnRotation,
        SpawnParams);

    if (Proj)
    {
        Proj->InitProjectile(CachedStats.EffectiveDamage,
                             Def->BallisticsConfig,
                             InstigatorASC);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
bool UWeaponComponent::TryReload()
{
    const UBRWeaponDefinition* Def = GetWeaponDefinition();
    if (!Def) return false;
    if (ReserveAmmo <= 0) return false;
    if (CurrentAmmo >= Def->MagSize + CachedStats.MagSizeBonus) return false;

    // GAS ability UBRGA_Reload plays the montage, then calls CommitReload()
    return true;
}

void UWeaponComponent::CommitReload()
{
    const UBRWeaponDefinition* Def = GetWeaponDefinition();
    if (!Def) return;

    const int32 MaxMag   = Def->MagSize + CachedStats.MagSizeBonus;
    const int32 Needed   = MaxMag - CurrentAmmo;
    const int32 ToReload = FMath::Min(Needed, ReserveAmmo);

    CurrentAmmo += ToReload;
    ReserveAmmo -= ToReload;

    OnWeaponReloaded.Broadcast();
}

// ─────────────────────────────────────────────────────────────────────────────
void UWeaponComponent::BeginADS()   { bIsADS = true; }
void UWeaponComponent::EndADS()     { bIsADS = false; }

// ─────────────────────────────────────────────────────────────────────────────
FVector2D UWeaponComponent::GetRecoilDelta() const
{
    const UBRWeaponDefinition* Def = GetWeaponDefinition();
    if (!Def || !Def->RecoilPatternCurve) return FVector2D::ZeroVector;

    const float T = static_cast<float>(ShotCounter);
    const float Vertical   = Def->RecoilPatternCurve->GetFloatValue(T)
                             * CachedStats.RecoilVertScale;
    // Horizontal: secondary curve or random within horizontal scale
    const float Horizontal = FMath::RandRange(-0.5f, 0.5f)
                             * CachedStats.RecoilHorizScale;

    return FVector2D(Horizontal, Vertical);
}

void UWeaponComponent::BeginRecoilRecovery()
{
    RecoilRecoveryTimer = 0.3f;
}

// ─────────────────────────────────────────────────────────────────────────────
void UWeaponComponent::RebuildAttachmentStats()
{
    CachedStats.Reset();

    if (!CurrentInstance) return;

    for (const FBRAttachmentStatMod& Mod : CurrentInstance->GetAttachmentMods())
    {
        CachedStats.EffectiveDamage    += Mod.DamageDelta;
        CachedStats.SpreadBase         += Mod.SpreadDelta;
        CachedStats.RecoilVertScale    += Mod.RecoilVertDelta;
        CachedStats.RecoilHorizScale   += Mod.RecoilHorizDelta;
        CachedStats.ReloadTimeScale    += Mod.ReloadTimeDelta;
        CachedStats.MagSizeBonus       += Mod.MagSizeDelta;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
float UWeaponComponent::GetCurrentSpread() const
{
    const float Base = CachedStats.SpreadBase;
    return bIsADS ? Base * CachedStats.SpreadADS : Base;
}

// ─────────────────────────────────────────────────────────────────────────────
const UBRWeaponDefinition* UWeaponComponent::GetWeaponDefinition() const
{
    return CurrentInstance ? CurrentInstance->GetDefinition() : nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
float UWeaponComponent::GetFireInterval() const
{
    const UBRWeaponDefinition* Def = GetWeaponDefinition();
    if (!Def || Def->FireRate <= 0.f) return 0.1f;
    return (60.f / Def->FireRate) / CachedStats.FireRateMultiplier;
}

bool UWeaponComponent::IsReadyToFire() const
{
    return CurrentInstance != nullptr
        && CurrentAmmo > 0
        && FireCooldown <= 0.f;
}

void UWeaponComponent::ConsumeSingleRound()
{
    --CurrentAmmo;
    CurrentAmmo = FMath::Max(0, CurrentAmmo);
}

FVector UWeaponComponent::ApplyBallistics(const FVector& RawDirection,
    float Distance) const
{
    // Simple gravity drop approximation for long-range projectile preview
    const UBRWeaponDefinition* Def = GetWeaponDefinition();
    if (!Def) return RawDirection;

    const float TimeOfFlight = Distance / Def->BallisticsConfig.MuzzleVelocity;
    const float Drop = 0.5f * 980.f * TimeOfFlight * TimeOfFlight; // cm

    FVector Result = RawDirection.GetSafeNormal() * Distance;
    Result.Z -= Drop;
    return Result.GetSafeNormal();
}

// ─────────────────────────────────────────────────────────────────────────────
void UWeaponComponent::OnRep_CurrentAmmo()
{
    // UI delegate will fire via InventoryComponent — nothing to do here
}

void UWeaponComponent::OnRep_CurrentInstance()
{
    RebuildAttachmentStats();
    OnWeaponEquipped.Broadcast(CurrentInstance);
}

USkeletalMeshComponent* UWeaponComponent::GetWeaponMeshComponent() const
{
    // The weapon mesh lives on the equipped weapon actor attached to the character
    // Walk the owner's attached actors to find the weapon
    if (AActor* Owner = GetOwner())
    {
        TArray<AActor*> Attached;
        Owner->GetAttachedActors(Attached);
        for (AActor* A : Attached)
        {
            if (AWeaponBase* W = Cast<AWeaponBase>(A))
            {
                return W->GetWeaponMesh();
            }
        }
    }
    return nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
void UWeaponComponent::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME_CONDITION(UWeaponComponent, CurrentAmmo,    COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UWeaponComponent, ReserveAmmo,    COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UWeaponComponent, CurrentInstance, COND_OwnerOnly);
}
