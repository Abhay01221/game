#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "GameplayTagContainer.h"
#include "UBRAnimInstance.generated.h"

class ABRCharacterBase;
class UBRCharacterMovementComponent;

/**
 * UBRAnimInstance
 * C++ base for the character Animation Blueprint.
 * Owns all state variables the Anim BP reads — the Anim BP never calls
 * GetCharacterMovement() or casts to ABRCharacterBase directly.
 * All values are updated in NativeUpdateAnimation, thread-safe for
 * multi-threaded animation evaluation.
 */
UCLASS()
class BRCHARACTER_API UBRAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    virtual void NativeInitializeAnimation() override;
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;

    // ──────────────────────────────────────────────────────────────────
    // These UPROPERTY values are the Anim BP's read-only data contract.
    // State machine transitions read these; C++ writes them every frame.
    // ──────────────────────────────────────────────────────────────────

    // ── Locomotion ────────────────────────────────────────────────────
    /** World-space speed — drives blend space X axis */
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Locomotion")
    float Speed = 0.f;

    /** Lateral direction relative to aim direction (-180 to 180) */
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Locomotion")
    float Direction = 0.f;

    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Locomotion")
    bool bIsInAir = false;

    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Locomotion")
    bool bIsCrouching = false;

    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Locomotion")
    bool bIsProne = false;

    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Locomotion")
    bool bIsSliding = false;

    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Locomotion")
    bool bIsParachuting = false;

    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Locomotion")
    bool bIsVaulting = false;

    /** Acceleration magnitude 0–1 — controls lean/strafe blend */
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Locomotion")
    float AccelerationAmount = 0.f;

    // ── Combat ────────────────────────────────────────────────────────
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Combat")
    bool bIsADS = false;

    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Combat")
    bool bIsFiring = false;

    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Combat")
    bool bIsReloading = false;

    /** Aim pitch –90 to +90 — drives upper body AimOffset */
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Combat")
    float AimPitch = 0.f;

    /** Aim yaw clamped –90 to +90 — lean correction */
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Combat")
    float AimYaw = 0.f;

    // ── Vehicle ───────────────────────────────────────────────────────
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Vehicle")
    bool bIsInVehicle = false;

    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Vehicle")
    int32 VehicleSeatIndex = -1;

    // ── Status ────────────────────────────────────────────────────────
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Status")
    bool bIsDead = false;

    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Status")
    bool bIsKnockedDown = false;  // DBNO future feature hook

    // ── IK / Procedural ──────────────────────────────────────────────
    /** Left hand IK target in local space — weapon foregrip socket */
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|IK")
    FTransform LeftHandIKTransform;

    /** Foot IK enabled when grounded */
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|IK")
    bool bEnableFootIK = true;

    // ── Recoil ────────────────────────────────────────────────────────
    /** Additive recoil offset applied to the aim bone — driven by WeaponComponent */
    UPROPERTY(BlueprintReadOnly, Category="BR|Anim|Recoil")
    FRotator RecoilRotation = FRotator::ZeroRotator;

protected:
    UPROPERTY(Transient)
    TObjectPtr<ABRCharacterBase> OwnerCharacter;

    UPROPERTY(Transient)
    TObjectPtr<UBRCharacterMovementComponent> OwnerMovement;

private:
    void UpdateLocomotion(float DeltaSeconds);
    void UpdateCombat();
    void UpdateRecoil(float DeltaSeconds);
    void UpdateIK();

    FRotator CurrentRecoil = FRotator::ZeroRotator;
    float RecoilInterpSpeed = 20.f;
};
