#include "Game/ABRGameState.h"

#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

// ─────────────────────────────────────────────────────────────────────────────
ABRGameState::ABRGameState()
{
    // GameState always relevant — every client needs it
    bAlwaysRelevant = true;
    NetUpdateFrequency = 10.f;  // zone/count updates don't need 60Hz
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRGameState::SetMatchState(EBRMatchState NewState)
{
    if (!HasAuthority()) return;
    MatchState = NewState;
    OnRep_MatchState();  // fire locally on server too
}

void ABRGameState::SetAlivePlayerCount(int32 Count)
{
    if (!HasAuthority()) return;
    AlivePlayerCount = Count;
    OnRep_AlivePlayerCount();
}

void ABRGameState::SetLobbyCountdown(float Seconds)
{
    if (!HasAuthority()) return;
    LobbyCountdownRemaining = Seconds;
    // Tick down on server — clients receive periodic snapshots
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRGameState::UpdateZoneState(const FVector& Center, float Radius,
                                    const FVector& InNextCenter, float InNextRadius,
                                    EZonePhase Phase)
{
    if (!HasAuthority()) return;

    ZoneCenter    = Center;
    ZoneRadius    = Radius;
    NextZoneCenter = InNextCenter;
    NextZoneRadius = InNextRadius;
    ZonePhase     = Phase;

    OnRep_ZoneState();  // local broadcast on server
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRGameState::AddKillFeedEntry(const FString& KillerName,
                                     const FString& VictimName)
{
    if (!HasAuthority()) return;

    FBRKillFeedEntry Entry;
    Entry.KillerName = KillerName;
    Entry.VictimName = VictimName;
    Entry.Timestamp  = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

    if (KillFeed.Num() >= MaxKillFeedEntries)
    {
        KillFeed.RemoveAt(0);
    }
    KillFeed.Add(Entry);

    OnRep_KillFeed();  // local broadcast on server
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRGameState::OnRep_MatchState()
{
    OnMatchStateChanged.Broadcast(MatchState);
}

void ABRGameState::OnRep_AlivePlayerCount()
{
    OnAliveCountChanged.Broadcast(AlivePlayerCount);
}

void ABRGameState::OnRep_ZoneState()
{
    OnZoneStateChanged.Broadcast(ZoneCenter, ZoneRadius);
}

void ABRGameState::OnRep_KillFeed()
{
    if (KillFeed.Num() > 0)
    {
        OnKillFeedUpdated.Broadcast(KillFeed.Last());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRGameState::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    // Match state — all clients
    DOREPLIFETIME(ABRGameState, MatchState);
    DOREPLIFETIME(ABRGameState, AlivePlayerCount);
    DOREPLIFETIME(ABRGameState, LobbyCountdownRemaining);

    // Zone — all clients (needed for minimap, circle VFX)
    DOREPLIFETIME(ABRGameState, ZoneCenter);
    DOREPLIFETIME(ABRGameState, ZoneRadius);
    DOREPLIFETIME(ABRGameState, NextZoneCenter);
    DOREPLIFETIME(ABRGameState, NextZoneRadius);
    DOREPLIFETIME(ABRGameState, ZonePhase);

    // Kill feed — all clients
    DOREPLIFETIME(ABRGameState, KillFeed);
}
