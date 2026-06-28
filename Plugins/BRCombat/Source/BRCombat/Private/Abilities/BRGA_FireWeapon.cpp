#include "Abilities/BRGA_FireWeapon.h"

#include "AbilitySystemComponent.h"
#include "GameplayEffectTypes.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Camera/CameraComponent.h"

#include "BRCharacter/Character/ABRCharacterBase.h"
#include "BRCombat/Weapons/BRWeaponComponent.h"
#include "BRNetworking/AntiCheat/UBRAntiCheatValidator.h"
#include "BRCombat/Data/BRWeaponDefinition.h"
#include "BRCore/Types/BRNetTypes.h"
#include "BRCore/Types/BRCoreTypes.h"
#include "BRCharacter/AbilitySystem/UBRAbilitySystemComponent.h"

// ─────────────────────────────────────────────────────────────────────────────
UBRGA_FireWeapon::UBRGA_FireWeapon()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

    // Block other abilities while firing (no reload during burst)
    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(TEXT("State.Reloading")));
    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(TEXT("State.Dead")));
    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(TEXT("State.InVehicle.Passenger")));
}

// ─────────────────────────────────────────────────────────────────────────────
bool UBRGA_FireWeapon::CanActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayTagContainer* SourceTags,
    const FGameplayTagContainer* TargetTags,
    FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!Super::CanActivateAbility(Handle, ActorInfo,
        SourceTags, TargetTags, OptionalRelevantTags))
    {
        return false;
    }

    // Weapon must exist and have ammo
    const ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get());
    if (!Char) return false;

    const UWeaponComponent* WC = Char->GetWeaponComponent();
    return WC && WC->GetCurrentAmmo() > 0 && WC->GetCurrentInstance() != nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_FireWeapon::ActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    bTriggerHeld = true;

    // Add state tag so animation and movement know we're firing
    ActorInfo->AbilitySystemComponent->AddLooseGameplayTag(FiringStateTag);

    // Execute first shot immediately
    PerformFire(ActorInfo);

    // Full-auto: schedule repeated shots at fire rate
    ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get());
    if (!Char) return;

    if (UWeaponComponent* WC = Char->GetWeaponComponent())
    {
        const UBRWeaponDefinition* Def = WC->GetWeaponDefinition();
        if (Def && Def->DefaultFireMode == EFireMode::FullAuto)
        {
            const float FireInterval = 60.f / FMath::Max(Def->FireRate, 1.f);
            Char->GetWorldTimerManager().SetTimer(
                FullAutoHandle,
                [this, ActorInfo]()
                {
                    if (bTriggerHeld && IsActive())
                    {
                        PerformFire(ActorInfo);
                    }
                },
                FireInterval, true);
        }
        else
        {
            // Semi-auto / burst: end immediately after one shot
            EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_FireWeapon::InputReleased(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo)
{
    bTriggerHeld = false;
    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_FireWeapon::EndAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    bool bReplicateEndAbility, bool bWasCancelled)
{
    // Clear full-auto timer
    if (ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get()))
    {
        Char->GetWorldTimerManager().ClearTimer(FullAutoHandle);
    }

    // Remove firing tag
    if (ActorInfo->AbilitySystemComponent.IsValid())
    {
        ActorInfo->AbilitySystemComponent->RemoveLooseGameplayTag(FiringStateTag);

        // Trigger recoil recovery
        if (ABRCharacterBase* Char =
            Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get()))
        {
            if (UWeaponComponent* WC = Char->GetWeaponComponent())
            {
                WC->BeginRecoilRecovery();
            }
        }
    }

    Super::EndAbility(Handle, ActorInfo, ActivationInfo,
        bReplicateEndAbility, bWasCancelled);
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_FireWeapon::PerformFire(const FGameplayAbilityActorInfo* ActorInfo)
{
    ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get());
    if (!Char) return;

    UWeaponComponent* WC = Char->GetWeaponComponent();
    if (!WC) return;

    const FVector MuzzleLoc = GetMuzzleLocation(ActorInfo);
    const FVector AimDir    = GetAimDirection(ActorInfo);

    // Apply ammo cost GE
    if (AmmoCostEffect)
    {
        FGameplayEffectSpecHandle CostSpec =
            MakeOutgoingGameplayEffectSpec(AmmoCostEffect);
        ApplyGameplayEffectSpecToOwner(
            GetCurrentAbilitySpecHandle(),
            ActorInfo,
            GetCurrentActivationInfo(),
            CostSpec);
    }

    // Gameplay Cue: muzzle flash + shot sound (cosmetic, local predicted)
    if (MuzzleCueTag.IsValid())
    {
        FGameplayCueParameters CueParams;
        CueParams.Location = MuzzleLoc;
        CueParams.Normal   = AimDir;
        ActorInfo->AbilitySystemComponent->ExecuteGameplayCue(
            MuzzleCueTag, CueParams);
    }

    // Build client hit result for server validation
    const UBRWeaponDefinition* Def = WC->GetWeaponDefinition();
    if (!Def) return;

    if (Def->BallisticsConfig.FireType == EFireType::Hitscan)
    {
        // Client performs local trace for immediate feedback
        FHitResult LocalHit;
        const FVector End = MuzzleLoc + AimDir * Def->BallisticsConfig.MaxRange;

        FCollisionQueryParams Params;
        Params.AddIgnoredActor(Char);
        Params.bTraceComplex = true;

        GetWorld()->LineTraceSingleByChannel(
            LocalHit, MuzzleLoc, End, ECC_GameTraceChannel1, Params);

        // Send to server for authoritative validation
        FBRClientHitResult HitResult;
        HitResult.TargetActor      = LocalHit.GetActor();
        HitResult.HitBoneName      = LocalHit.BoneName;
        HitResult.HitLocation      = LocalHit.Location;
        HitResult.ClientPosition   = Char->GetActorLocation();
        HitResult.ClientTimestamp  =
            GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
        HitResult.WeaponTag        = Def->WeaponTag;

        Server_ValidateAndApplyHit(HitResult);
    }
    else
    {
        // Projectile: server spawns authoritatively
        if (ActorInfo->IsNetAuthority())
        {
            WC->SpawnProjectile(MuzzleLoc, AimDir,
                Cast<UBRAbilitySystemComponent>(
                    ActorInfo->AbilitySystemComponent.Get()));
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRGA_FireWeapon::Server_ValidateAndApplyHit_Implementation(
    FBRClientHitResult HitResult)
{
    ABRCharacterBase* Shooter =
        Cast<ABRCharacterBase>(GetAvatarActorFromActorInfo());
    if (!Shooter) return;

    ABRCharacterBase* Target =
        Cast<ABRCharacterBase>(HitResult.TargetActor.Get());

    // Run anti-cheat validation pipeline
    UBRAntiCheatValidator* Validator =
        NewObject<UBRAntiCheatValidator>(this);   // ideally pooled in GameMode

    const float ServerTime = GetWorld()->GetTimeSeconds();
    const EBRHitValidationResult Result =
        Validator->ValidateHit(HitResult, Shooter, Target, ServerTime);

    if (Result != EBRHitValidationResult::Accepted)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("UBRGA_FireWeapon: Hit rejected [%d] from %s"),
            static_cast<int32>(Result),
            *Shooter->GetName());
        return;
    }

    // Hit accepted — apply damage GE to target
    if (Target && Target->IsAlive() && DamageEffect)
    {
        UBRAbilitySystemComponent* TargetASC =
            Cast<UBRAbilitySystemComponent>(
                Target->GetAbilitySystemComponent());
        if (!TargetASC) return;

        FGameplayEffectContextHandle Context =
            Shooter->GetAbilitySystemComponent()->MakeEffectContext();
        Context.AddSourceObject(Shooter);
        Context.AddHitResult(FHitResult()); // bone name set separately via SetParms

        FGameplayEffectSpecHandle DmgSpec =
            Shooter->GetAbilitySystemComponent()->MakeOutgoingSpec(
                DamageEffect, GetAbilityLevel(), Context);

        // Set damage magnitude from weapon cached stats
        if (UWeaponComponent* WC = Shooter->GetWeaponComponent())
        {
            const float Damage = WC->GetCurrentCachedStats().EffectiveDamage;
            DmgSpec.Data->SetSetByCallerMagnitude(
                FGameplayTag::RequestGameplayTag(TEXT("Data.Damage")),
                Damage);
        }

        TargetASC->ApplyGameplayEffectSpecToSelf(*DmgSpec.Data.Get());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
FVector UBRGA_FireWeapon::GetMuzzleLocation(
    const FGameplayAbilityActorInfo* ActorInfo) const
{
    const ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get());
    if (!Char) return FVector::ZeroVector;

    if (USkeletalMeshComponent* Mesh = Char->GetMesh())
    {
        return Mesh->GetSocketLocation(TEXT("S_Muzzle"));
    }
    return Char->GetActorLocation() + FVector(0, 0, 60.f);
}

// ─────────────────────────────────────────────────────────────────────────────
FVector UBRGA_FireWeapon::GetAimDirection(
    const FGameplayAbilityActorInfo* ActorInfo) const
{
    const ABRCharacterBase* Char =
        Cast<ABRCharacterBase>(ActorInfo->AvatarActor.Get());
    if (!Char) return FVector::ForwardVector;

    // Use control rotation for aim direction (camera-aligned)
    if (const AController* C = Char->GetController())
    {
        return C->GetControlRotation().Vector();
    }
    return Char->GetActorForwardVector();
}
