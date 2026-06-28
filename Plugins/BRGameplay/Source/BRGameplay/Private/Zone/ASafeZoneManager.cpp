#include "Zone/ASafeZoneManager.h"

#include "Engine/World.h"
#include "TimerManager.h"
#include "Curves/CurveFloat.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"

#include "Data/BRZoneConfig.h"
#include "Game/ABRGameState.h"
#include "BRCharacter/Character/ABRCharacterBase.h"
#include "BRCore/Types/BRCoreTypes.h"
#include "BRCore/Types/BRNetTypes.h"

// ─────────────────────────────────────────────────────────────────────────────
ASafeZoneManager::ASafeZoneManager()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = false;  // zone state syncs through ABRGameState, not this actor
    SetActorTickInterval(0.1f); // 10 Hz is enough for zone vis update
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::BeginPlay()
{
    Super::BeginPlay();

    // Build timeline from the ShrinkCurve asset
    if (ShrinkCurve)
    {
        FOnTimelineFloat ProgressDelegate;
        ProgressDelegate.BindUFunction(this, GET_FUNCTION_NAME_CHECKED(
            ASafeZoneManager, OnShrinkTimelineUpdate));
        ShrinkTimeline.AddInterpFloat(ShrinkCurve, ProgressDelegate);

        FOnTimelineEvent FinishedDelegate;
        FinishedDelegate.BindUFunction(this, GET_FUNCTION_NAME_CHECKED(
            ASafeZoneManager, OnShrinkTimelineFinished));
        ShrinkTimeline.SetTimelineFinishedFunc(FinishedDelegate);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    ShrinkTimeline.TickTimeline(DeltaTime);
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::StartZoneSequence()
{
    if (!HasAuthority()) return;
    if (!ZoneConfig)
    {
        UE_LOG(LogTemp, Error, TEXT("ASafeZoneManager: No ZoneConfig assigned!"));
        return;
    }

    PhaseIndex = 0;

    // Set initial zone to full map
    const FBRZonePhaseData& FirstPhase = ZoneConfig->Phases[0];
    CurrentRadius    = FirstPhase.StartRadius;
    NextRadius       = FirstPhase.FinalRadius;
    CurrentZoneCenter = FVector::ZeroVector;   // map center
    NextZoneCenter    = GenerateNextZoneCenter();

    SyncToGameState();
    BeginPhaseWait();
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::BeginPhaseWait()
{
    if (!ZoneConfig || !ZoneConfig->Phases.IsValidIndex(PhaseIndex)) return;

    const FBRZonePhaseData& Phase = ZoneConfig->Phases[PhaseIndex];
    CurrentPhase       = EZonePhase::Waiting;
    CurrentDamagePerTick = 0.f;

    OnZonePhaseChanged.Broadcast(CurrentPhase, Phase.WaitTime);
    OnZoneUpdated.Broadcast(CurrentZoneCenter, CurrentRadius, 0.f);
    SyncToGameState();

    GetWorldTimerManager().SetTimer(
        PhaseWaitHandle,
        this,
        &ASafeZoneManager::OnWaitTimerExpired,
        Phase.WaitTime,
        false);
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::OnWaitTimerExpired()
{
    BeginPhaseShrink();
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::BeginPhaseShrink()
{
    if (!ZoneConfig || !ZoneConfig->Phases.IsValidIndex(PhaseIndex)) return;

    const FBRZonePhaseData& Phase = ZoneConfig->Phases[PhaseIndex];
    CurrentPhase         = EZonePhase::Shrinking;
    CurrentDamagePerTick = Phase.DamagePerTick;

    OnZonePhaseChanged.Broadcast(CurrentPhase, Phase.ShrinkTime);
    SyncToGameState();

    // Scale the timeline to match this phase's shrink duration
    ShrinkTimeline.SetPlayRate(1.f / FMath::Max(Phase.ShrinkTime, 0.1f));
    ShrinkTimeline.PlayFromStart();

    // Begin damage ticking
    GetWorldTimerManager().SetTimer(
        DamageTickHandle,
        this,
        &ASafeZoneManager::ApplyOutOfZoneDamage,
        DamageTickInterval,
        true);
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::OnShrinkTimelineUpdate(float Alpha)
{
    // Alpha is driven by ShrinkCurve (0 = phase start radius, 1 = final radius)
    CurrentRadius     = FMath::Lerp(CurrentRadius, NextRadius, Alpha);
    CurrentZoneCenter = FMath::Lerp(CurrentZoneCenter, NextZoneCenter, Alpha);

    OnZoneUpdated.Broadcast(CurrentZoneCenter, CurrentRadius, CurrentDamagePerTick);
    SyncToGameState();
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::OnShrinkTimelineFinished()
{
    GetWorldTimerManager().ClearTimer(DamageTickHandle);
    AdvanceToNextPhase();
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::AdvanceToNextPhase()
{
    ++PhaseIndex;

    if (!ZoneConfig->Phases.IsValidIndex(PhaseIndex))
    {
        // All phases done — zone is final, keep dealing damage infinitely
        CurrentPhase = EZonePhase::Final;
        CurrentDamagePerTick = ZoneConfig->Phases.Last().DamagePerTick * 2.f;
        OnZonePhaseChanged.Broadcast(CurrentPhase, 0.f);

        GetWorldTimerManager().SetTimer(
            DamageTickHandle,
            this,
            &ASafeZoneManager::ApplyOutOfZoneDamage,
            DamageTickInterval,
            true);
        return;
    }

    // Prepare radii for the upcoming phase
    const FBRZonePhaseData& NextPhase = ZoneConfig->Phases[PhaseIndex];
    NextRadius    = NextPhase.FinalRadius;
    NextZoneCenter = GenerateNextZoneCenter();

    BeginPhaseWait();
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::ApplyOutOfZoneDamage()
{
    if (!HasAuthority()) return;

    // Iterate all characters in world — only punish those outside zone
    TArray<AActor*> Characters;
    UGameplayStatics::GetAllActorsOfClass(
        GetWorld(), ABRCharacterBase::StaticClass(), Characters);

    for (AActor* Actor : Characters)
    {
        if (ABRCharacterBase* Char = Cast<ABRCharacterBase>(Actor))
        {
            if (!Char->IsAlive()) continue;
            if (IsActorInsideZone(Char)) continue;

            FGameplayTagContainer DamageTags;
            DamageTags.AddTag(FBRGameplayTags::Get().Damage_Zone);

            Char->ApplyDamage(CurrentDamagePerTick, this, DamageTags);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
bool ASafeZoneManager::IsActorInsideZone(const AActor* Actor) const
{
    if (!Actor) return false;
    const float DistSq = FVector::DistSquared2D(
        Actor->GetActorLocation(), CurrentZoneCenter);
    return DistSq <= (CurrentRadius * CurrentRadius);
}

// ─────────────────────────────────────────────────────────────────────────────
FVector ASafeZoneManager::GenerateNextZoneCenter() const
{
    // New center must fit entirely inside current zone
    const float MaxOffset = FMath::Max(0.f, CurrentRadius - NextRadius);
    const FVector RandomOffset = FMath::VRand() * FMath::FRand() * MaxOffset;
    return FVector(CurrentZoneCenter.X + RandomOffset.X,
                   CurrentZoneCenter.Y + RandomOffset.Y,
                   CurrentZoneCenter.Z);
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::ForceNextPhase()
{
    GetWorldTimerManager().ClearTimer(PhaseWaitHandle);
    ShrinkTimeline.Stop();
    GetWorldTimerManager().ClearTimer(DamageTickHandle);
    AdvanceToNextPhase();
}

// ─────────────────────────────────────────────────────────────────────────────
void ASafeZoneManager::SyncToGameState() const
{
    if (ABRGameState* GS = GetWorld()->GetGameState<ABRGameState>())
    {
        GS->UpdateZoneState(CurrentZoneCenter, CurrentRadius,
                            NextZoneCenter, NextRadius,
                            CurrentPhase);
    }
}
