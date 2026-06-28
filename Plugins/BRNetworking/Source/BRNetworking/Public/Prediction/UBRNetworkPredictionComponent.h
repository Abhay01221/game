#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BRCore/Types/BRNetTypes.h"
#include "UBRNetworkPredictionComponent.generated.h"

/**
 * UBRNetworkPredictionComponent
 * Buffers client moves for reconciliation and provides server-side
 * lag-compensated position history for hit validation.
 * Attached to every ABRCharacterBase.
 */
UCLASS(ClassGroup=(BR), meta=(BlueprintSpawnableComponent))
class BRNETWORKING_API UBRNetworkPredictionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UBRNetworkPredictionComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
                               FActorComponentTickFunction* ThisTickFunction) override;

    // ── Client: move recording ────────────────────────────────────────
    /** Called by CMC every predicted move — stores in circular buffer */
    void RecordMove(const FBRMoveRecord& Move);

    /** Called when server correction arrives — replays buffered moves */
    void ApplyServerCorrection(const FBRServerCorrection& Correction);

    // ── Server: lag compensation ──────────────────────────────────────
    /**
     * Returns the position this character was at (server time) for lag comp.
     * Used by hit validation to rewind before tracing.
     */
    FVector GetHistoricPosition(float ServerTimestamp) const;
    FRotator GetHistoricRotation(float ServerTimestamp) const;

    /** Called every server tick to record position snapshot */
    void RecordServerSnapshot(float ServerTime, const FVector& Pos,
                              const FRotator& Rot);

    // ── Config ────────────────────────────────────────────────────────
    /** How many seconds of position history to retain for lag comp */
    UPROPERTY(EditDefaultsOnly, Category="BR|Network")
    float LagCompensationHistorySeconds = 1.0f;

    /** Max client-to-server RTT before correction is forced (ms) */
    UPROPERTY(EditDefaultsOnly, Category="BR|Network")
    float MaxRTTThreshold = 300.f;

private:
    // ── Client move buffer ────────────────────────────────────────────
    static constexpr int32 MoveBufferSize = 128;
    TArray<FBRMoveRecord> MoveBuffer;
    int32 MoveBufferHead = 0;

    // ── Server position history (circular) ───────────────────────────
    static constexpr int32 SnapshotBufferSize = 64;

    struct FPositionSnapshot
    {
        float  ServerTime = 0.f;
        FVector Position  = FVector::ZeroVector;
        FRotator Rotation = FRotator::ZeroRotator;
    };

    TArray<FPositionSnapshot> SnapshotBuffer;
    int32 SnapshotHead = 0;

    /** Linear interpolate between two snapshots at a given timestamp */
    bool FindSnapshotsAtTime(float Timestamp,
                              FPositionSnapshot& OutA,
                              FPositionSnapshot& OutB,
                              float& OutAlpha) const;
};
