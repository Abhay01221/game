#include "Prediction/UBRNetworkPredictionComponent.h"

#include "GameFramework/Actor.h"
#include "Engine/World.h"

// ─────────────────────────────────────────────────────────────────────────────
UBRNetworkPredictionComponent::UBRNetworkPredictionComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    // Only tick on server (position history) and owning client (move buffer)
    PrimaryComponentTick.bStartWithTickEnabled = true;
    SetIsReplicatedByDefault(false);  // this component is local-only
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRNetworkPredictionComponent::BeginPlay()
{
    Super::BeginPlay();

    MoveBuffer.SetNum(MoveBufferSize);
    SnapshotBuffer.SetNum(SnapshotBufferSize);
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRNetworkPredictionComponent::TickComponent(float DeltaTime,
    ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // Server: snapshot current position for lag compensation
    if (GetOwner() && GetOwner()->HasAuthority())
    {
        RecordServerSnapshot(
            GetWorld()->GetTimeSeconds(),
            GetOwner()->GetActorLocation(),
            GetOwner()->GetActorRotation());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRNetworkPredictionComponent::RecordMove(const FBRMoveRecord& Move)
{
    MoveBuffer[MoveBufferHead % MoveBufferSize] = Move;
    ++MoveBufferHead;
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRNetworkPredictionComponent::ApplyServerCorrection(
    const FBRServerCorrection& Correction)
{
    // Discard moves older than the acked move ID
    // Find the acked move in the buffer
    int32 AckedIndex = INDEX_NONE;
    for (int32 i = 0; i < MoveBufferSize; ++i)
    {
        if (MoveBuffer[i].MoveID == Correction.AckedMoveID)
        {
            AckedIndex = i;
            break;
        }
    }

    if (AckedIndex == INDEX_NONE) return;

    // Teleport character to server-corrected position
    if (AActor* Owner = GetOwner())
    {
        Owner->SetActorLocation(Correction.ServerPosition,
            false, nullptr, ETeleportType::TeleportPhysics);
        Owner->SetActorRotation(Correction.ServerRotation);
    }

    // Replay all moves after the acked one
    // (UCharacterMovementComponent handles the actual replay via CMC internals;
    //  this component's role is to hold the buffer and trigger the correction.)
    const int32 HeadIndex = MoveBufferHead % MoveBufferSize;
    for (int32 i = (AckedIndex + 1) % MoveBufferSize;
         i != HeadIndex;
         i = (i + 1) % MoveBufferSize)
    {
        // In UE5, CMC replays automatically after SetActorLocation correction.
        // This loop is a hook for custom replay logic if needed.
        (void)MoveBuffer[i];
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRNetworkPredictionComponent::RecordServerSnapshot(float ServerTime,
    const FVector& Pos, const FRotator& Rot)
{
    FPositionSnapshot& Snap = SnapshotBuffer[SnapshotHead % SnapshotBufferSize];
    Snap.ServerTime = ServerTime;
    Snap.Position   = Pos;
    Snap.Rotation   = Rot;
    ++SnapshotHead;

    // Prune snapshots older than history window — optional since we overwrite
}

// ─────────────────────────────────────────────────────────────────────────────
FVector UBRNetworkPredictionComponent::GetHistoricPosition(
    float ServerTimestamp) const
{
    FPositionSnapshot A, B;
    float Alpha = 0.f;

    if (FindSnapshotsAtTime(ServerTimestamp, A, B, Alpha))
    {
        return FMath::Lerp(A.Position, B.Position, Alpha);
    }

    // Fallback: current position
    return GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
}

FRotator UBRNetworkPredictionComponent::GetHistoricRotation(
    float ServerTimestamp) const
{
    FPositionSnapshot A, B;
    float Alpha = 0.f;

    if (FindSnapshotsAtTime(ServerTimestamp, A, B, Alpha))
    {
        return FMath::Lerp(A.Rotation, B.Rotation, Alpha);
    }

    return GetOwner() ? GetOwner()->GetActorRotation() : FRotator::ZeroRotator;
}

// ─────────────────────────────────────────────────────────────────────────────
bool UBRNetworkPredictionComponent::FindSnapshotsAtTime(float Timestamp,
    FPositionSnapshot& OutA, FPositionSnapshot& OutB, float& OutAlpha) const
{
    // Walk backwards from head to find the two snapshots bracketing Timestamp
    const int32 Count = FMath::Min(SnapshotHead, SnapshotBufferSize);

    const FPositionSnapshot* Prev = nullptr;
    const FPositionSnapshot* Next = nullptr;

    for (int32 i = Count - 1; i >= 0; --i)
    {
        const int32 Idx = (SnapshotHead - 1 - i + SnapshotBufferSize)
                          % SnapshotBufferSize;
        const FPositionSnapshot& Snap = SnapshotBuffer[Idx];

        if (Snap.ServerTime <= Timestamp)
        {
            Prev = &Snap;
            break;
        }
        Next = &Snap;
    }

    if (!Prev) return false;
    if (!Next)
    {
        OutA = OutB = *Prev;
        OutAlpha = 0.f;
        return true;
    }

    const float Range = Next->ServerTime - Prev->ServerTime;
    OutAlpha = (Range > KINDA_SMALL_NUMBER)
        ? (Timestamp - Prev->ServerTime) / Range
        : 0.f;

    OutA = *Prev;
    OutB = *Next;
    return true;
}
