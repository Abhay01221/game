#include "Player/ABRPlayerState.h"
#include "Net/UnrealNetwork.h"

void ABRPlayerState::AddKill()
{
    if (!HasAuthority()) return;
    ++KillCount;
    OnRep_KillCount();
}

void ABRPlayerState::SetFinishRank(int32 Rank)
{
    if (!HasAuthority()) return;
    FinishRank = Rank;
}

void ABRPlayerState::OnRep_KillCount()
{
    OnKillCountChanged.Broadcast(KillCount);
}

void ABRPlayerState::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ABRPlayerState, KillCount);
    DOREPLIFETIME(ABRPlayerState, FinishRank);
}
