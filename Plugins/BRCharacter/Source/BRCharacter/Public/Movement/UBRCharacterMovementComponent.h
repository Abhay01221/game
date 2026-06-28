#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UBRCharacterMovementComponent.generated.h"

/** Custom movement modes appended after EMovementMode::MOVE_Custom */
UENUM(BlueprintType)
enum class EBRCustomMovementMode : uint8
{
    CMOVE_None       = 0,
    CMOVE_Prone      = 1,   // full body prone, reduced speed
    CMOVE_Slide      = 2,   // momentum-preserving crouch slide
    CMOVE_Vault      = 3,   // root-motion driven obstacle vault
    CMOVE_Parachute  = 4,   // freefall + glide after plane exit
};

/**
 * UBRCharacterMovementComponent
 * Extends UCharacterMovementComponent with BR-specific movement states:
 * prone, slide, vault, and parachute — all prediction-safe.
 */
UCLASS()
class BRCHARACTER_API UBRCharacterMovementComponent
    : public UCharacterMovementComponent
{
    GENERATED_BODY()

public:
    UBRCharacterMovementComponent();

    //~ UCharacterMovementComponent overrides
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
                               FActorComponentTickFunction* ThisTickFunction) override;
    virtual float GetMaxSpeed() const override;
    virtual void UpdateFromCompressedFlags(uint8 Flags) override;
    virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
    virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode,
                                       uint8 PreviousCustomMode) override;
    virtual void PhysCustom(float DeltaTime, int32 Iterations) override;

    // ── Prone ─────────────────────────────────────────────────────────
    /** Request enter prone — validated server-side */
    UFUNCTION(BlueprintCallable, Category="BR|Movement")
    void EnterProne();

    UFUNCTION(BlueprintCallable, Category="BR|Movement")
    void ExitProne();

    UFUNCTION(BlueprintPure, Category="BR|Movement")
    bool IsProne() const { return bWantsToProne; }

    // ── Slide ─────────────────────────────────────────────────────────
    /** Attempt slide from sprint — requires minimum speed */
    UFUNCTION(BlueprintCallable, Category="BR|Movement")
    void TrySlide();

    UFUNCTION(BlueprintPure, Category="BR|Movement")
    bool IsSliding() const;

    // ── Parachute ─────────────────────────────────────────────────────
    UFUNCTION(BlueprintCallable, Category="BR|Movement")
    void DeployParachute();

    UFUNCTION(BlueprintCallable, Category="BR|Movement")
    void CutParachute();

    UFUNCTION(BlueprintPure, Category="BR|Movement")
    bool IsParachuting() const;

    // ── Vault ─────────────────────────────────────────────────────────
    /** Triggered by GAS UBRGA_Vault — root motion takes over */
    void BeginVault(const FVector& VaultTargetLocation);
    void EndVault();

    // ── Tuning (set per-character in Blueprint defaults) ──────────────

    UPROPERTY(EditDefaultsOnly, Category="BR|Movement|Prone")
    float ProneMaxSpeed = 120.f;

    UPROPERTY(EditDefaultsOnly, Category="BR|Movement|Prone")
    float ProneCapsuleHalfHeight = 30.f;

    UPROPERTY(EditDefaultsOnly, Category="BR|Movement|Slide")
    float SlideMinEnterSpeed = 450.f;

    UPROPERTY(EditDefaultsOnly, Category="BR|Movement|Slide")
    float SlideFriction = 0.05f;

    UPROPERTY(EditDefaultsOnly, Category="BR|Movement|Slide")
    float SlideMaxDuration = 1.4f;

    UPROPERTY(EditDefaultsOnly, Category="BR|Movement|Parachute")
    float ParachuteMaxHorizontalSpeed = 1200.f;

    UPROPERTY(EditDefaultsOnly, Category="BR|Movement|Parachute")
    float ParachuteTerminalVelocity = -600.f;  // cm/s downward

    UPROPERTY(EditDefaultsOnly, Category="BR|Movement|Parachute")
    float ParachuteGlideRatio = 1.8f;           // horizontal / vertical

protected:
    // ── Internal state ────────────────────────────────────────────────
    bool bWantsToProne      = false;
    bool bProneActive       = false;
    float SlideTimer        = 0.f;
    bool bVaultActive       = false;
    FVector VaultTarget     = FVector::ZeroVector;

    // ── Custom phys functions ─────────────────────────────────────────
    void PhysProne(float DeltaTime);
    void PhysSlide(float DeltaTime, int32 Iterations);
    void PhysParachute(float DeltaTime);

    /** Resize capsule smoothly to avoid clipping */
    void SetCapsuleHalfHeightSmooth(float TargetHalfHeight, float DeltaTime);

    /** Check if there's room above to stand up */
    bool CanStandUp() const;

    /** Validate slide entry conditions */
    bool CanSlide() const;

private:
    float DefaultCapsuleHalfHeight = 0.f;
    float DefaultMaxWalkSpeed      = 0.f;
};

// ── Saved Move extension ──────────────────────────────────────────────────────
/** Extends FSavedMove_Character to pack custom flags into compressed bits */
class BRCHARACTER_API FBRSavedMove : public FSavedMove_Character
{
    using Super = FSavedMove_Character;
public:
    uint8 bSavedWantsProne  : 1;
    uint8 bSavedWantsSlide  : 1;
    uint8 bSavedParachute   : 1;

    FBRSavedMove()
        : bSavedWantsProne(0), bSavedWantsSlide(0), bSavedParachute(0) {}

    virtual void Clear() override;
    virtual uint8 GetCompressedFlags() const override;
    virtual bool CanCombineWith(const FSavedMovePtr& NewMove,
                                ACharacter* InCharacter,
                                float MaxDelta) const override;
    virtual void SetMoveFor(ACharacter* C, float InDeltaTime,
                            FVector const& NewAccel,
                            FNetworkPredictionData_Client_Character& ClientData) override;
    virtual void PrepMoveFor(ACharacter* C) override;
};

class BRCHARACTER_API FBRNetworkPredictionData_Client
    : public FNetworkPredictionData_Client_Character
{
    using Super = FNetworkPredictionData_Client_Character;
public:
    FBRNetworkPredictionData_Client(const UCharacterMovementComponent& ClientMovement);
    virtual FSavedMovePtr AllocateNewMove() override;
};
