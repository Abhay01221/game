#include "AntiCheat/UBRAntiCheatValidator.h"

#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

#include "BRCharacter/Character/ABRCharacterBase.h"
#include "Prediction/UBRNetworkPredictionComponent.h"
#include "BRCore/Types/BRNetTypes.h"

// ─────────────────────────────────────────────────────────────────────────────
EBRHitValidationResult UBRAntiCheatValidator::ValidateHit(
    const FBRClientHitResult& ClientHit,
    ABRCharacterBase* Shooter,
    ABRCharacterBase* Target,
    float ServerTime)
{
    // 1. Timestamp sanity — reject shots from the future or too far in the past
    {
        EBRHitValidationResult R = CheckTimestamp(
            ClientHit.ClientTimestamp, ServerTime);
        if (R != EBRHitValidationResult::Accepted)
        {
            const APlayerController* PC =
                Cast<APlayerController>(Shooter->GetController());
            RecordViolation(PC, R, ServerTime);
            return R;
        }
    }

    // 2. Shot rate limiting
    {
        const APlayerController* PC =
            Cast<APlayerController>(Shooter->GetController());
        EBRHitValidationResult R = CheckShotRate(PC, ServerTime);
        if (R != EBRHitValidationResult::Accepted)
        {
            RecordViolation(PC, R, ServerTime);
            return R;
        }
    }

    // 3. Rewind target to the timestamp the client fired at
    //    Use target's lag compensation buffer
    FVector RewindedTargetPos = Target->GetActorLocation();  // fallback

    if (UBRNetworkPredictionComponent* PredComp =
        Target->FindComponentByClass<UBRNetworkPredictionComponent>())
    {
        // Adjust for client RTT: target was at this position when client shot
        const float RTT = 0.05f; // rough 50ms; replace with actual RTT from PlayerState
        const float ShotServerTime = ClientHit.ClientTimestamp + RTT;
        RewindedTargetPos = PredComp->GetHistoricPosition(
            FMath::Min(ShotServerTime, ServerTime));
    }

    // 4. Position delta — was the target actually near where client claims?
    {
        EBRHitValidationResult R = CheckPositionDelta(
            RewindedTargetPos, ClientHit.HitLocation);
        if (R != EBRHitValidationResult::Accepted)
        {
            const APlayerController* PC =
                Cast<APlayerController>(Shooter->GetController());
            RecordViolation(PC, R, ServerTime);
            return R;
        }
    }

    // 5. Shooter speed check — was shooter moving at a valid speed when they fired?
    {
        EBRHitValidationResult R = CheckShooterSpeed(
            Shooter, ClientHit.ClientTimestamp, ServerTime);
        if (R != EBRHitValidationResult::Accepted)
        {
            const APlayerController* PC =
                Cast<APlayerController>(Shooter->GetController());
            RecordViolation(PC, R, ServerTime);
            return R;
        }
    }

    // 6. Hit range sanity
    {
        EBRHitValidationResult R = CheckHitRange(
            Shooter, Target, ClientHit.ClientTimestamp);
        if (R != EBRHitValidationResult::Accepted)
        {
            const APlayerController* PC =
                Cast<APlayerController>(Shooter->GetController());
            RecordViolation(PC, R, ServerTime);
            return R;
        }
    }

    return EBRHitValidationResult::Accepted;
}

// ─────────────────────────────────────────────────────────────────────────────
bool UBRAntiCheatValidator::ValidateMovement(ABRCharacterBase* Character,
                                              const FVector& NewPosition,
                                              float DeltaTime)
{
    if (!Character) return true;

    const FVector OldPosition = Character->GetActorLocation();
    const float Distance  = FVector::Dist(OldPosition, NewPosition);
    const float SpeedCmS  = (DeltaTime > 0.f) ? Distance / DeltaTime : 0.f;

    if (SpeedCmS > MaxSpeedCmS)
    {
        const APlayerController* PC =
            Cast<APlayerController>(Character->GetController());

        UE_LOG(LogTemp, Warning,
            TEXT("UBRAntiCheat: Speed violation: %.0f cm/s by %s"),
            SpeedCmS,
            PC ? *PC->GetPlayerState<APlayerState>()->GetPlayerName() : TEXT("Unknown"));

        RecordViolation(PC, EBRHitValidationResult::RejectedSpeed,
            Character->GetWorld() ? Character->GetWorld()->GetTimeSeconds() : 0.f);

        // Server corrects position back
        Character->SetActorLocation(OldPosition,
            false, nullptr, ETeleportType::TeleportPhysics);
        return false;
    }

    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
bool UBRAntiCheatValidator::IsFlagged(const APlayerController* Controller) const
{
    if (!Controller) return false;

    const FBRViolationRecord* Record =
        ViolationMap.Find(TWeakObjectPtr<const APlayerController>(Controller));

    return Record && Record->bFlagged;
}

void UBRAntiCheatValidator::ClearViolations(const APlayerController* Controller)
{
    ViolationMap.Remove(
        TWeakObjectPtr<const APlayerController>(Controller));
}

// ─────────────────────────────────────────────────────────────────────────────
EBRHitValidationResult UBRAntiCheatValidator::CheckTimestamp(
    float ClientTimestamp, float ServerTime) const
{
    const float Age = ServerTime - ClientTimestamp;

    if (Age < -0.5f)
    {
        // Shot from the future — impossible on legit client
        return EBRHitValidationResult::RejectedTimestamp;
    }
    if (Age > MaxTimestampAgeSec)
    {
        // Too old — likely replayed packet or exploit
        return EBRHitValidationResult::RejectedTimestamp;
    }
    return EBRHitValidationResult::Accepted;
}

// ─────────────────────────────────────────────────────────────────────────────
EBRHitValidationResult UBRAntiCheatValidator::CheckPositionDelta(
    const FVector& RewindedTargetPos,
    const FVector& ClientReportedHitPos) const
{
    const float Delta = FVector::Dist(RewindedTargetPos, ClientReportedHitPos);

    if (Delta > MaxPositionErrorCm)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("UBRAntiCheat: Position delta too large: %.0f cm"), Delta);
        return EBRHitValidationResult::RejectedPosition;
    }
    return EBRHitValidationResult::Accepted;
}

// ─────────────────────────────────────────────────────────────────────────────
EBRHitValidationResult UBRAntiCheatValidator::CheckShooterSpeed(
    ABRCharacterBase* Shooter,
    float ClientTimestamp,
    float ServerTime) const
{
    if (!Shooter) return EBRHitValidationResult::Accepted;

    // Get shooter's rewound velocity from prediction component
    if (UBRNetworkPredictionComponent* PredComp =
        Shooter->FindComponentByClass<UBRNetworkPredictionComponent>())
    {
        const float RTT = 0.05f;
        const FVector PosNow = PredComp->GetHistoricPosition(ServerTime);
        const FVector PosThen = PredComp->GetHistoricPosition(
            ClientTimestamp + RTT);

        const float TimeDelta = ServerTime - (ClientTimestamp + RTT);
        if (TimeDelta > KINDA_SMALL_NUMBER)
        {
            const float Speed = FVector::Dist(PosNow, PosThen) / TimeDelta;
            if (Speed > MaxSpeedCmS)
            {
                return EBRHitValidationResult::RejectedSpeed;
            }
        }
    }
    return EBRHitValidationResult::Accepted;
}

// ─────────────────────────────────────────────────────────────────────────────
EBRHitValidationResult UBRAntiCheatValidator::CheckShotRate(
    const APlayerController* Controller, float ServerTime)
{
    if (!Controller) return EBRHitValidationResult::Accepted;

    TWeakObjectPtr<const APlayerController> Key(Controller);
    float& LastShot = LastShotTimeMap.FindOrAdd(Key, -999.f);
    int32& Count    = ShotCountMap.FindOrAdd(Key, 0);

    const float Elapsed = ServerTime - LastShot;

    if (Elapsed < 1.0f)
    {
        ++Count;
        if (static_cast<float>(Count) > MaxShotRatePerSec)
        {
            return EBRHitValidationResult::RejectedRateLimit;
        }
    }
    else
    {
        Count    = 1;
        LastShot = ServerTime;
    }

    return EBRHitValidationResult::Accepted;
}

// ─────────────────────────────────────────────────────────────────────────────
EBRHitValidationResult UBRAntiCheatValidator::CheckHitRange(
    ABRCharacterBase* Shooter,
    ABRCharacterBase* Target,
    float ClientTimestamp) const
{
    if (!Shooter || !Target) return EBRHitValidationResult::Accepted;

    const float Distance = FVector::Dist(Shooter->GetActorLocation(),
                                          Target->GetActorLocation());
    if (Distance > MaxHitRangeCm)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("UBRAntiCheat: Hit range violation: %.0f cm"), Distance);
        return EBRHitValidationResult::RejectedRange;
    }
    return EBRHitValidationResult::Accepted;
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRAntiCheatValidator::RecordViolation(const APlayerController* Controller,
                                             EBRHitValidationResult Reason,
                                             float ServerTime)
{
    if (!Controller) return;

    TWeakObjectPtr<const APlayerController> Key(Controller);
    FBRViolationRecord& Record = ViolationMap.FindOrAdd(Key);
    Record.LastViolationTime = ServerTime;

    switch (Reason)
    {
        case EBRHitValidationResult::RejectedPosition:
            ++Record.PositionViolations; break;
        case EBRHitValidationResult::RejectedSpeed:
            ++Record.SpeedViolations; break;
        case EBRHitValidationResult::RejectedRateLimit:
            ++Record.RateLimitViolations; break;
        default: break;
    }

    const int32 Total = Record.PositionViolations
                      + Record.SpeedViolations
                      + Record.RateLimitViolations;

    if (Total >= ViolationFlagThreshold && !Record.bFlagged)
    {
        Record.bFlagged = true;
        LogViolation(Controller, Reason);

        // Hook: notify game mode or external anti-cheat service
        // e.g. GameMode->FlagPlayerForReview(Controller);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRAntiCheatValidator::LogViolation(const APlayerController* Controller,
                                          EBRHitValidationResult Reason) const
{
    const FString PlayerName = Controller && Controller->GetPlayerState<APlayerState>()
        ? Controller->GetPlayerState<APlayerState>()->GetPlayerName()
        : TEXT("Unknown");

    const TCHAR* ReasonStr = TEXT("Unknown");
    switch (Reason)
    {
        case EBRHitValidationResult::RejectedPosition:  ReasonStr = TEXT("Position"); break;
        case EBRHitValidationResult::RejectedSpeed:     ReasonStr = TEXT("Speed");    break;
        case EBRHitValidationResult::RejectedRange:     ReasonStr = TEXT("Range");    break;
        case EBRHitValidationResult::RejectedTimestamp: ReasonStr = TEXT("Timestamp");break;
        case EBRHitValidationResult::RejectedRateLimit: ReasonStr = TEXT("RateLimit");break;
        default: break;
    }

    UE_LOG(LogTemp, Warning,
        TEXT("[AC-FLAG] Player '%s' flagged for: %s"),
        *PlayerName, ReasonStr);
}
