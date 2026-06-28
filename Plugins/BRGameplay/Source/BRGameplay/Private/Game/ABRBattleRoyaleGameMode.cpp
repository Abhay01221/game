 #include "Game/ABRBattleRoyaleGameMode.h"

#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

#include "Game/ABRGameState.h"
#include "Player/ABRPlayerState.h"
#include "BRCharacter/Character/ABRCharacterBase.h"
#include "Zone/ASafeZoneManager.h"
#include "Loot/ULootSpawnSubsystem.h"
#include "Game/ADropPlaneManager.h"
#include "BRCore/Types/BRCoreTypes.h"

// ─────────────────────────────────────────────────────────────────────────────
ABRBattleRoyaleGameMode::ABRBattleRoyaleGameMode()
{
    bUseSeamlessTravel = true;
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::InitGame(const FString& MapName,
    const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);

    // Pre-warm loot spawn subsystem — loads DataAssets async before players arrive
    if (ULootSpawnSubsystem* LootSub =
        GetGameInstance()->GetSubsystem<ULootSpawnSubsystem>())
    {
        LootSub->PrewarmLootTables();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::StartPlay()
{
    Super::StartPlay();

    SpawnSafeZoneManager();
    SpawnDropPlaneManager();
    SetMatchState(EBRMatchState::WaitingForPlayers);

    // Poll alive player count every 5 seconds
    GetWorldTimerManager().SetTimer(AlivePollHandle, this,
        &ABRBattleRoyaleGameMode::PollAlivePlayers, 5.f, true);
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    ++ConnectedPlayerCount;
    ++AlivePlayerCount;

    // If we hit minimum players, start lobby countdown
    if (ConnectedPlayerCount >= MinPlayersToStart &&
        CurrentMatchState == EBRMatchState::WaitingForPlayers)
    {
        Phase_StartLobbyCountdown();
    }

    // Update GameState player count
    if (ABRGameState* GS = GetGameState<ABRGameState>())
    {
        GS->SetAlivePlayerCount(AlivePlayerCount);
    }

    // Bind to the character's death delegate so GameMode hears about it
    // without BRCharacter depending on BRGameplay
    if (APawn* Pawn = NewPlayer->GetPawn())
    {
        if (ABRCharacterBase* Char = Cast<ABRCharacterBase>(Pawn))
        {
            Char->OnCharacterDied.AddDynamic(
                this, &ABRBattleRoyaleGameMode::OnCharacterDiedCallback);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::Logout(AController* Exiting)
{
    Super::Logout(Exiting);
    --ConnectedPlayerCount;

    // Treat disconnect as death if match is running
    if (CurrentMatchState == EBRMatchState::InProgress)
    {
        if (APawn* Pawn = Exiting->GetPawn())
        {
            if (ABRCharacterBase* Char = Cast<ABRCharacterBase>(Pawn))
            {
                if (Char->IsAlive())
                {
                    Char->HandleDeath(nullptr);
                }
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::NotifyPlayerDied(ABRCharacterBase* DeadCharacter,
                                                AActor* Killer)
{
    if (!DeadCharacter) return;

    --AlivePlayerCount;
    AlivePlayerCount = FMath::Max(0, AlivePlayerCount);

    AssignFinishRank(DeadCharacter);

    // Update GameState
    if (ABRGameState* GS = GetGameState<ABRGameState>())
    {
        GS->SetAlivePlayerCount(AlivePlayerCount);
    }

    // Award kill to killer's PlayerState
    if (ABRPlayerState* KillerPS = Killer
        ? Cast<ABRPlayerState>(Cast<APawn>(Killer)->GetPlayerState())
        : nullptr)
    {
        KillerPS->AddKill();
        BroadcastKillFeed(KillerPS,
            Cast<ABRPlayerState>(DeadCharacter->GetPlayerState()));
        OnPlayerKilled.Broadcast(
            Cast<ABRPlayerState>(DeadCharacter->GetPlayerState()), KillerPS);
    }

    // Check win condition: 1 player remaining
    if (AlivePlayerCount <= 1 && CurrentMatchState == EBRMatchState::InProgress)
    {
        // Find the last surviving character
        for (TActorIterator<ABRCharacterBase> It(GetWorld()); It; ++It)
        {
            if ((*It)->IsAlive())
            {
                Phase_EndGame(*It);
                return;
            }
        }
        Phase_EndGame(nullptr); // edge case: simultaneous deaths
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::SetMatchState(EBRMatchState NewState)
{
    CurrentMatchState = NewState;

    if (ABRGameState* GS = GetGameState<ABRGameState>())
    {
        GS->SetMatchState(NewState);
    }

    OnMatchStateAdvanced.Broadcast(NewState);
    UE_LOG(LogTemp, Log, TEXT("ABRGameMode: MatchState -> %d"),
           static_cast<int32>(NewState));
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::Phase_WaitForPlayers()
{
    SetMatchState(EBRMatchState::WaitingForPlayers);
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::Phase_StartLobbyCountdown()
{
    SetMatchState(EBRMatchState::LobbyCountdown);

    GetWorldTimerManager().SetTimer(LobbyCountdownHandle, this,
        &ABRBattleRoyaleGameMode::OnLobbyCountdownFinished,
        LobbyCountdownDuration, false);

    if (ABRGameState* GS = GetGameState<ABRGameState>())
    {
        GS->SetLobbyCountdown(LobbyCountdownDuration);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::OnLobbyCountdownFinished()
{
    Phase_SpawnDropPlane();
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::Phase_SpawnDropPlane()
{
    SetMatchState(EBRMatchState::DropPhase);

    if (DropPlaneManager)
    {
        DropPlaneManager->BeginDropSequence();
    }

    // Force-jump anyone still on plane after delay
    GetWorldTimerManager().SetTimer(ForcedJumpHandle, this,
        &ABRBattleRoyaleGameMode::OnForcedJumpTimer,
        ForcedJumpDelay, false);
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::OnForcedJumpTimer()
{
    // Force-eject players still on plane
    if (DropPlaneManager)
    {
        DropPlaneManager->ForceEjectAll();
    }
    Phase_BeginMainGame();
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::Phase_BeginMainGame()
{
    SetMatchState(EBRMatchState::InProgress);

    // Kick off zone shrink sequence
    if (SafeZoneManager)
    {
        SafeZoneManager->StartZoneSequence();
    }

    // Trigger loot spawn across the map
    if (ULootSpawnSubsystem* LootSub =
        GetGameInstance()->GetSubsystem<ULootSpawnSubsystem>())
    {
        LootSub->SpawnInitialLoot();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::Phase_EndGame(ABRCharacterBase* Winner)
{
    SetMatchState(EBRMatchState::EndGame);

    GetWorldTimerManager().ClearTimer(AlivePollHandle);

    if (Winner)
    {
        if (ABRPlayerState* WinnerPS =
            Cast<ABRPlayerState>(Winner->GetPlayerState()))
        {
            WinnerPS->SetFinishRank(1);
        }
    }

    if (ABRGameState* GS = GetGameState<ABRGameState>())
    {
        GS->SetMatchState(EBRMatchState::EndGame);
    }

    // Return to lobby after 30 seconds
    FTimerHandle ReturnHandle;
    GetWorldTimerManager().SetTimer(ReturnHandle,
        [this]() { GetWorld()->ServerTravel(TEXT("/Game/Maps/Lobby")); },
        30.f, false);
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::PollAlivePlayers()
{
    // Recount alive players — handles edge cases like disconnects mid-game
    int32 Count = 0;
    for (TActorIterator<ABRCharacterBase> It(GetWorld()); It; ++It)
    {
        if ((*It)->IsAlive()) ++Count;
    }
    AlivePlayerCount = Count;

    if (ABRGameState* GS = GetGameState<ABRGameState>())
    {
        GS->SetAlivePlayerCount(AlivePlayerCount);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::AssignFinishRank(ABRCharacterBase* Character)
{
    if (!Character) return;
    ++FinishRankCounter;

    // Rank is assigned in reverse: first to die = highest rank number
    const int32 Rank = MaxPlayers - FinishRankCounter + 1;
    if (ABRPlayerState* PS = Cast<ABRPlayerState>(Character->GetPlayerState()))
    {
        PS->SetFinishRank(Rank);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::BroadcastKillFeed(ABRPlayerState* Killer,
                                                 ABRPlayerState* Victim) const
{
    if (ABRGameState* GS = GetGameState<ABRGameState>())
    {
        GS->AddKillFeedEntry(
            Killer ? Killer->GetPlayerName() : TEXT("Zone"),
            Victim ? Victim->GetPlayerName() : TEXT("Unknown"));
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRBattleRoyaleGameMode::SpawnSafeZoneManager()
{
    if (!SafeZoneManagerClass) return;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    SafeZoneManager = GetWorld()->SpawnActor<ASafeZoneManager>(
        SafeZoneManagerClass, FVector::ZeroVector, FRotator::ZeroRotator, Params);
}

void ABRBattleRoyaleGameMode::SpawnDropPlaneManager()
{
    if (!DropPlaneManagerClass) return;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    DropPlaneManager = GetWorld()->SpawnActor<ADropPlaneManager>(
        DropPlaneManagerClass, FVector::ZeroVector, FRotator::ZeroRotator, Params);
}

// ─────────────────────────────────────────────────────────────────────────────
// Delegate callback — bound in PostLogin so BRCharacter never depends on BRGameplay
void ABRBattleRoyaleGameMode::OnCharacterDiedCallback(ABRCharacterBase* DeadCharacter,
                                                       AActor* Killer)
{
    NotifyPlayerDied(DeadCharacter, Killer);
}
