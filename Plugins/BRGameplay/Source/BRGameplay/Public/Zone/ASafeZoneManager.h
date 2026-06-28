#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/TimelineComponent.h"
#include "BRCore/Types/BRCoreTypes.h"
#include "ASafeZoneManager.generated.h"

class UCurveFloat;
class UBRZoneConfig;
class ABRCharacterBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnZonePhaseChanged,
    EZonePhase, NewPhase,
    float, TimeUntilShrink);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnZoneUpdated,
    FVector, NewCenter,
    float, NewRadius,
    float, DamagePerTick);

/**
 * ASafeZoneManager
 * Authoritative server actor: manages all zone phases via timeline,
 * applies out-of-zone damage ticks, and replicates zone state to GameState.
 */
UCLASS()
class BRGAMEPLAY_API ASafeZoneManager : public AActor
{
    GENERATED_BODY()

public:
    ASafeZoneManager();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    /** Called by GameMode when the match starts — kicks off Phase 0 wait */
    UFUNCTION(BlueprintCallable, Category="BR|Zone")
    void StartZoneSequence();

    /** Force-advance to the next phase (used for testing / admin commands) */
    UFUNCTION(BlueprintCallable, Category="BR|Zone", meta=(DevelopmentOnly))
    void ForceNextPhase();

    // ── Accessors ─────────────────────────────────────────────────────
    UFUNCTION(BlueprintPure, Category="BR|Zone")
    FVector GetCurrentZoneCenter() const { return CurrentZoneCenter; }

    UFUNCTION(BlueprintPure, Category="BR|Zone")
    float GetCurrentZoneRadius() const  { return CurrentRadius; }

    UFUNCTION(BlueprintPure, Category="BR|Zone")
    float GetNextZoneRadius() const     { return NextRadius; }

    UFUNCTION(BlueprintPure, Category="BR|Zone")
    FVector GetNextZoneCenter() const   { return NextZoneCenter; }

    UFUNCTION(BlueprintPure, Category="BR|Zone")
    EZonePhase GetCurrentPhase() const  { return CurrentPhase; }

    // ── Delegates ─────────────────────────────────────────────────────
    UPROPERTY(BlueprintAssignable, Category="BR|Zone")
    FOnZonePhaseChanged OnZonePhaseChanged;

    UPROPERTY(BlueprintAssignable, Category="BR|Zone")
    FOnZoneUpdated OnZoneUpdated;

protected:
    // ── Config ────────────────────────────────────────────────────────
    /** Zone phase definitions — set in BP defaults or GameMode */
    UPROPERTY(EditDefaultsOnly, Category="BR|Zone")
    TObjectPtr<UBRZoneConfig> ZoneConfig;

    /** Curve used for smooth radius interpolation (X=time 0-1, Y=radius) */
    UPROPERTY(EditDefaultsOnly, Category="BR|Zone")
    TObjectPtr<UCurveFloat> ShrinkCurve;

    /** How often (seconds) to apply out-of-zone damage */
    UPROPERTY(EditDefaultsOnly, Category="BR|Zone")
    float DamageTickInterval = 1.0f;

    // ── Runtime state ─────────────────────────────────────────────────
    UPROPERTY(BlueprintReadOnly, Category="BR|Zone")
    EZonePhase CurrentPhase = EZonePhase::Waiting;

    UPROPERTY(BlueprintReadOnly, Category="BR|Zone")
    int32 PhaseIndex = 0;

    UPROPERTY(BlueprintReadOnly, Category="BR|Zone")
    FVector CurrentZoneCenter  = FVector::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category="BR|Zone")
    float CurrentRadius        = 0.f;

    UPROPERTY(BlueprintReadOnly, Category="BR|Zone")
    FVector NextZoneCenter     = FVector::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category="BR|Zone")
    float NextRadius           = 0.f;

    UPROPERTY(BlueprintReadOnly, Category="BR|Zone")
    float CurrentDamagePerTick = 0.f;

private:
    // ── Timeline ──────────────────────────────────────────────────────
    FTimeline ShrinkTimeline;

    /** Shrink: interpolates CurrentRadius toward NextRadius each tick */
    UFUNCTION()
    void OnShrinkTimelineUpdate(float Alpha);

    /** Called when shrink finishes — advance to wait phase */
    UFUNCTION()
    void OnShrinkTimelineFinished();

    // ── Phase management ──────────────────────────────────────────────
    void BeginPhaseWait();
    void BeginPhaseShrink();
    void AdvanceToNextPhase();

    /** Pick a random point within current zone for the next zone center */
    FVector GenerateNextZoneCenter() const;

    // ── Damage ────────────────────────────────────────────────────────
    FTimerHandle DamageTickHandle;

    UFUNCTION()
    void ApplyOutOfZoneDamage();

    bool IsActorInsideZone(const AActor* Actor) const;

    // ── Wait timer ────────────────────────────────────────────────────
    FTimerHandle PhaseWaitHandle;

    UFUNCTION()
    void OnWaitTimerExpired();

    /** Push current state to ABRGameState for replication */
    void SyncToGameState() const;
};
