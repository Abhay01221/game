#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "BRCore/Types/BRCoreTypes.h"
#include "BRCore/Types/BRNetTypes.h"
#include "UBRAntiCheatValidator.generated.h"

class ABRCharacterBase;
class UBRNetworkPredictionComponent;

/** Result of a server-side hit validation */
UENUM()
enum class EBRHitValidationResult : uint8
{
    Accepted,           // hit confirmed — apply damage
    RejectedPosition,   // client position too far from server rewind
    RejectedSpeed,      // character moving too fast at time of shot
    RejectedRange,      // distance from shooter to target implausible
    RejectedTimestamp,  // timestamp too old or in the future
    RejectedRateLimit,  // too many shots per second for this weapon
};

/** Accumulated violation record per player — wiped on legitimate play */
USTRUCT()
struct BRNETWORKING_API FBRViolationRecord
{
    GENERATED_BODY()

    int32 PositionViolations  = 0;
    int32 SpeedViolations     = 0;
    int32 RateLimitViolations = 0;
    float LastViolationTime   = 0.f;
    bool  bFlagged            = false;   // soft-flag for review
};

/**
 * UBRAntiCheatValidator
 * Server-only: validates client hit results, position sanity, speed,
 * and rate limits. Never instantiated on clients — stripped from client cook.
 */
UCLASS(NotBlueprintable)
class BRNETWORKING_API UBRAntiCheatValidator : public UObject
{
    GENERATED_BODY()

public:
    /**
     * Full validation pipeline for a client-reported hit.
     * Called by UBRGA_FireWeapon on the server before applying damage.
     */
    EBRHitValidationResult ValidateHit(
        const FBRClientHitResult& ClientHit,
        ABRCharacterBase* ShooterCharacter,
        ABRCharacterBase* TargetCharacter,
        float ServerTime);

    /**
     * Validate character movement each server tick.
     * Returns false and records violation if speed exceeds max.
     */
    bool ValidateMovement(ABRCharacterBase* Character,
                          const FVector& NewPosition,
                          float DeltaTime);

    /** Returns true if the player has enough violations to warrant action */
    bool IsFlagged(const APlayerController* Controller) const;

    /** Reset violation record (e.g., after a false positive review) */
    void ClearViolations(const APlayerController* Controller);

private:
    // ── Thresholds (loaded from DT_AntiCheatThresholds) ───────────────
    float MaxPositionErrorCm     = 300.f;   // max delta between client & rewind
    float MaxSpeedCmS            = 1600.f;  // sprint + 20% tolerance
    float MaxShotRatePerSec      = 15.f;    // hard cap even for fastest weapon
    float MaxHitRangeCm          = 120000.f; // 1200m — longer than any weapon
    float MaxTimestampAgeSec     = 1.5f;    // reject stale shots

    int32 ViolationFlagThreshold = 5;

    // ── Per-player state ──────────────────────────────────────────────
    TMap<TWeakObjectPtr<const APlayerController>,
         FBRViolationRecord> ViolationMap;

    TMap<TWeakObjectPtr<const APlayerController>,
         float> LastShotTimeMap;

    TMap<TWeakObjectPtr<const APlayerController>,
         int32> ShotCountMap;

    // ── Internal validators ───────────────────────────────────────────
    EBRHitValidationResult CheckTimestamp(float ClientTimestamp,
                                           float ServerTime) const;

    EBRHitValidationResult CheckPositionDelta(
        const FVector& RewindedTargetPos,
        const FVector& ClientReportedHitPos) const;

    EBRHitValidationResult CheckShooterSpeed(
        ABRCharacterBase* Shooter,
        float ClientTimestamp,
        float ServerTime) const;

    EBRHitValidationResult CheckShotRate(
        const APlayerController* Controller,
        float ServerTime);

    EBRHitValidationResult CheckHitRange(
        ABRCharacterBase* Shooter,
        ABRCharacterBase* Target,
        float ClientTimestamp) const;

    void RecordViolation(const APlayerController* Controller,
                         EBRHitValidationResult Reason,
                         float ServerTime);

    void LogViolation(const APlayerController* Controller,
                      EBRHitValidationResult Reason) const;
};
