#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "BRCore/Types/BRCoreTypes.h"
#include "ABRGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAliveCountChanged, int32, NewCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMatchStateChanged, EBRMatchState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKillFeedUpdated, const FBRKillFeedEntry&, Entry);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnZoneStateChanged,
    FVector, NewCenter, float, NewRadius);

/**
 * ABRGameState
 * Single source of replicated truth for every connected client:
 * match phase, alive count, zone geometry, and kill feed ring buffer.
 */
UCLASS()
class BRGAMEPLAY_API ABRGameState : public AGameStateBase
{
    GENERATED_BODY()

public:
    ABRGameState();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // ── Write API (server only) ───────────────────────────────────────
    void SetMatchState(EBRMatchState NewState);
    void SetAlivePlayerCount(int32 Count);
    void SetLobbyCountdown(float Seconds);
    void AddKillFeedEntry(const FString& KillerName, const FString& VictimName);

    void UpdateZoneState(const FVector& Center, float Radius,
                         const FVector& NextCenter, float NextRadius,
                         EZonePhase Phase);

    // ── Read API (all clients) ────────────────────────────────────────
    UFUNCTION(BlueprintPure, Category="BR|GameState")
    EBRMatchState GetMatchState() const    { return MatchState; }

    UFUNCTION(BlueprintPure, Category="BR|GameState")
    int32 GetAlivePlayerCount() const      { return AlivePlayerCount; }

    UFUNCTION(BlueprintPure, Category="BR|GameState")
    float GetLobbyCountdown() const        { return LobbyCountdownRemaining; }

    UFUNCTION(BlueprintPure, Category="BR|GameState")
    FVector GetZoneCenter() const          { return ZoneCenter; }

    UFUNCTION(BlueprintPure, Category="BR|GameState")
    float GetZoneRadius() const            { return ZoneRadius; }

    UFUNCTION(BlueprintPure, Category="BR|GameState")
    FVector GetNextZoneCenter() const      { return NextZoneCenter; }

    UFUNCTION(BlueprintPure, Category="BR|GameState")
    float GetNextZoneRadius() const        { return NextZoneRadius; }

    UFUNCTION(BlueprintPure, Category="BR|GameState")
    EZonePhase GetZonePhase() const        { return ZonePhase; }

    UFUNCTION(BlueprintPure, Category="BR|GameState")
    const TArray<FBRKillFeedEntry>& GetKillFeed() const { return KillFeed; }

    // ── Delegates (UI binds here — never polls) ───────────────────────
    UPROPERTY(BlueprintAssignable, Category="BR|GameState")
    FOnAliveCountChanged OnAliveCountChanged;

    UPROPERTY(BlueprintAssignable, Category="BR|GameState")
    FOnMatchStateChanged OnMatchStateChanged;

    UPROPERTY(BlueprintAssignable, Category="BR|GameState")
    FOnKillFeedUpdated OnKillFeedUpdated;

    UPROPERTY(BlueprintAssignable, Category="BR|GameState")
    FOnZoneStateChanged OnZoneStateChanged;

private:
    // ── Replicated properties ─────────────────────────────────────────

    UPROPERTY(ReplicatedUsing=OnRep_MatchState)
    EBRMatchState MatchState = EBRMatchState::WaitingForPlayers;

    UPROPERTY(ReplicatedUsing=OnRep_AlivePlayerCount)
    int32 AlivePlayerCount = 0;

    /** Tick-replicated via Iris dirty-flag — updates every second */
    UPROPERTY(Replicated)
    float LobbyCountdownRemaining = 0.f;

    // ── Zone geometry ─────────────────────────────────────────────────
    /** Quantized: 1cm precision is enough for zone rendering */
    UPROPERTY(ReplicatedUsing=OnRep_ZoneState)
    FVector_NetQuantize ZoneCenter     = FVector::ZeroVector;

    UPROPERTY(ReplicatedUsing=OnRep_ZoneState)
    float ZoneRadius                   = 0.f;

    UPROPERTY(Replicated)
    FVector_NetQuantize NextZoneCenter = FVector::ZeroVector;

    UPROPERTY(Replicated)
    float NextZoneRadius               = 0.f;

    UPROPERTY(Replicated)
    EZonePhase ZonePhase               = EZonePhase::Waiting;

    // ── Kill feed ring buffer (last 10 kills) ─────────────────────────
    UPROPERTY(ReplicatedUsing=OnRep_KillFeed)
    TArray<FBRKillFeedEntry> KillFeed;

    static constexpr int32 MaxKillFeedEntries = 10;

    // ── RepNotify handlers ────────────────────────────────────────────
    UFUNCTION()
    void OnRep_MatchState();

    UFUNCTION()
    void OnRep_AlivePlayerCount();

    UFUNCTION()
    void OnRep_ZoneState();

    UFUNCTION()
    void OnRep_KillFeed();
};
