#include "Animation/UBRAnimInstance.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameplayTagContainer.h"
#include "Camera/CameraComponent.h"

#include "BRCharacter/Character/ABRCharacterBase.h"
#include "Movement/UBRCharacterMovementComponent.h"
#include "BRCombat/Weapons/BRWeaponComponent.h"
#include "BRCore/Types/BRNetTypes.h"

// ─────────────────────────────────────────────────────────────────────────────
void UBRAnimInstance::NativeInitializeAnimation()
{
    Super::NativeInitializeAnimation();

    OwnerCharacter = Cast<ABRCharacterBase>(TryGetPawnOwner());
    if (OwnerCharacter)
    {
        OwnerMovement = Cast<UBRCharacterMovementComponent>(
            OwnerCharacter->GetCharacterMovement());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    if (!OwnerCharacter) return;

    // Dead characters freeze in ragdoll — no anim update needed
    if (bIsDead) return;

    UpdateLocomotion(DeltaSeconds);
    UpdateCombat();
    UpdateRecoil(DeltaSeconds);
    UpdateIK();
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRAnimInstance::UpdateLocomotion(float DeltaSeconds)
{
    if (!OwnerMovement) return;

    const FVector Velocity    = OwnerCharacter->GetVelocity();
    Speed                     = Velocity.Size2D();
    bIsInAir                  = OwnerMovement->IsFalling();
    bIsCrouching              = OwnerCharacter->bIsCrouched;
    bIsProne                  = OwnerMovement->IsProne();
    bIsSliding                = OwnerMovement->IsSliding();
    bIsParachuting            = OwnerMovement->IsParachuting();
    bEnableFootIK             = !bIsInAir && !bIsProne && !bIsSliding;

    // Direction: signed angle between velocity and actor forward
    if (Speed > 1.f)
    {
        const FRotator ActorRot = OwnerCharacter->GetActorRotation();
        const FRotator VelRot   = Velocity.Rotation();
        Direction = UKismetMathLibrary::NormalizedDeltaRotator(
            VelRot, ActorRot).Yaw;
    }
    else
    {
        Direction = 0.f;
    }

    // Acceleration amount (0–1) — used for lean blending
    const float MaxAccel = OwnerMovement->GetMaxAcceleration();
    AccelerationAmount = (MaxAccel > 0.f)
        ? FMath::Clamp(
            OwnerMovement->GetCurrentAcceleration().Size() / MaxAccel,
            0.f, 1.f)
        : 0.f;

    // GAS tag queries — avoid direct state reads for loose coupling
    bIsDead     = !OwnerCharacter->IsAlive();
    bIsVaulting = OwnerCharacter->GetAbilitySystemComponent()
        ? OwnerCharacter->GetAbilitySystemComponent()->HasMatchingGameplayTag(
            FBRGameplayTags::Get().State_Prone)   // reuse tag check for vault too
        : false;

    // Vehicle state
    bIsInVehicle = OwnerCharacter->GetAbilitySystemComponent()
        ? OwnerCharacter->GetAbilitySystemComponent()->HasMatchingGameplayTag(
            FBRGameplayTags::Get().State_InVehicle)
        : false;
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRAnimInstance::UpdateCombat()
{
    if (!OwnerCharacter) return;

    // Aim pitch/yaw for AimOffset blendspace
    const FRotator ControlRot = OwnerCharacter->GetBaseAimRotation();
    const FRotator ActorRot   = OwnerCharacter->GetActorRotation();
    const FRotator DeltaRot   = UKismetMathLibrary::NormalizedDeltaRotator(
        ControlRot, ActorRot);

    AimPitch = FMath::ClampAngle(DeltaRot.Pitch, -90.f, 90.f);
    AimYaw   = FMath::ClampAngle(DeltaRot.Yaw,   -90.f, 90.f);

    // Weapon component state
    if (UWeaponComponent* WC = OwnerCharacter->GetWeaponComponent())
    {
        bIsADS = WC->IsADS();
        // bIsFiring and bIsReloading driven by GAS ability tags
    }

    if (UAbilitySystemComponent* ASC =
        OwnerCharacter->GetAbilitySystemComponent())
    {
        // GAS tags set by abilities — Anim BP reads booleans, never tag containers
        const FBRGameplayTags& Tags = FBRGameplayTags::Get();

        // These tags get set by UBRGA_Reload and UBRGA_FireWeapon
        // Example: UBRGA_Reload adds tag "State.Reloading" while active
        bIsReloading = false;  // replaced by tag query below when tags are defined
        bIsFiring    = false;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRAnimInstance::UpdateRecoil(float DeltaSeconds)
{
    if (!OwnerCharacter) return;

    if (UWeaponComponent* WC = OwnerCharacter->GetWeaponComponent())
    {
        if (bIsFiring)
        {
            const FVector2D Delta = WC->GetRecoilDelta();
            CurrentRecoil += FRotator(Delta.Y, Delta.X, 0.f);
        }
        else
        {
            // Recover toward zero
            CurrentRecoil = FMath::RInterpTo(
                CurrentRecoil, FRotator::ZeroRotator,
                DeltaSeconds, RecoilInterpSpeed);
        }
    }

    RecoilRotation = CurrentRecoil;
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRAnimInstance::UpdateIK()
{
    if (!OwnerCharacter) return;
    if (bIsInAir || bIsProne || bIsInVehicle) return;

    // Left hand IK: snap to weapon's foregrip socket each frame
    if (UWeaponComponent* WC = OwnerCharacter->GetWeaponComponent())
    {
        if (USkeletalMeshComponent* WeaponMesh =
            WC->GetWeaponMeshComponent())  // forward declared in WeaponComponent
        {
            LeftHandIKTransform = WeaponMesh->GetSocketTransform(
                TEXT("S_Foregrip"),
                RTS_Component);
        }
    }
}
