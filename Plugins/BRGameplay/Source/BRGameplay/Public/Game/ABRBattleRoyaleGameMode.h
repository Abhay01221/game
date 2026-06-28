#pragma once

#include "CoreMinimal.h"
#include "Game/ABRGameModeBase.h"
#include "BRCore/Types/BRCoreTypes.h"
#include "ABRBattleRoyaleGameMode.generated.h"

class ASafeZoneManager;
class ADropPlaneManager;
class ULootSpawnSubsystem;
class ABRCharacterBase;
class ABRPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMatchStateAdvanced, EBRMatchState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlayerKilled,
    ABRPlayerState*, VictimState, ABRPlayerState*, KillerState);

/**
 * ABRBattleRoyaleGameMode
 * Orchestrates the full 100-player match lifecycle: lobby → drop → play → end.
 * Server-only — never replicated. Communicates via ABRGameState.
 */
UCLASS()
class BRGAMEPLAY_API ABRBattleRoyaleGameMode : public ABRGameModeBase
{
    GENERATED_BODY()

public:
    ABRBattleRoyaleGameMode();

    virtual void InitGame(const FString& MapName, const FString& Options,
                          FString& ErrorMessage) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void StartPlay() override;

    // ── Player death notification ─────────────────────────────────────
    /** Called by ABRCharacterBase::HandleDeath — awards kill, checks win */
    void NotifyPlayerDied(ABRCharacterBase* DeadCharacter, AActor* Killer);

    // ── Match phase accessors ─────────────────────────────────────────
    UFUNCTION(BlueprintPure, Category="BR|GameMode")
    EBRMatchState GetMatchState() const { return CurrentMatchState; }

    UFUNCTION(BlueprintPure, Category="BR|GameMode")
    int32 GetAlivePlayerCount() const { return AlivePlayerCount; }

    UFUNCTION(BlueprintPure, Category="BR|GameMode")
    int32 GetConnectedPlayerCount() const { return ConnectedPlayerCount; }

    // ── Delegates ─────────────────────────────────────────────────────
    UPROPERTY(BlueprintAssignable, Category="BR|GameMode")
    FOnMatchStateAdvanced OnMatchStateAdvanced;

    UPROPERTY(BlueprintAssignable, Category="BR|GameMode")
    FOnPlayerKilled OnPlayerKilled;

protected:
    // ── Config ────────────────────────────────────────────────────────
    UPROPERTY(EditDefaultsOnly, Category="BR|GameMode")
    int32 MaxPlayers = 100;

    UPROPERTY(EditDefaultsOnly, Category="BR|GameMode")
    int32 MinPlayersToStart = 2;       // lower for testing

    /** Countdown before plane departs (seconds) */
    UPROPERTY(EditDefaultsOnly, Category="BR|GameMode")
    float LobbyCountdownDuration = 60.f;

    /** Grace period on drop plane before forced-jump (seconds) */
    UPROPERTY(EditDefaultsOnly, Category="BR|GameMode")
    float ForcedJumpDelay = 30.f;

    // ── Child actor classes ───────────────────────────────────────────
    UPROPERTY(EditDefaultsOnly, Category="BR|GameMode")
    TSubclassOf<ASafeZoneManager> SafeZoneManagerClass;

    UPROPERTY(EditDefaultsOnly, Category="BR|GameMode")
    TSubclassOf<ADropPlaneManager> DropPlaneManagerClass;

    // ── Runtime ───────────────────────────────────────────────────────
    EBRMatchState CurrentMatchState = EBRMatchState::WaitingForPlayers;
    int32 AlivePlayerCount     = 0;
    int32 ConnectedPlayerCount = 0;
    int32 FinishRankCounter    = 0;   // counts down from MaxPlayers for rank

    TObjectPtr<ASafeZoneManager>  SafeZoneManager;
    TObjectPtr<ADropPlaneManager> DropPlaneManager;

    // ── Match phase transitions ───────────────────────────────────────
    void SetMatchState(EBRMatchState NewState);

    void Phase_WaitForPlayers();
    void Phase_StartLobbyCountdown();
    void Phase_SpawnDropPlane();
    void Phase_BeginMainGame();
    void Phase_EndGame(ABRCharacterBase* Winner);

    // ── Timers ────────────────────────────────────────────────────────
    FTimerHandle LobbyCountdownHandle;
    FTimerHandle ForcedJumpHandle;
    FTimerHandle AlivePollHandle;

    UFUNCTION()
    void OnLobbyCountdownFinished();

    UFUNCTION()
    void OnForcedJumpTimer();

    /** Ticks every 5s to cull disconnected players and sync GameState */
    UFUNCTION()
    void PollAlivePlayers();

    /** Bound to ABRCharacterBase::OnCharacterDied in PostLogin */
    UFUNCTION()
    void OnCharacterDiedCallback(ABRCharacterBase* DeadCharacter, AActor* Killer);

private:
    void SpawnSafeZoneManager();
    void SpawnDropPlaneManager();
    void AssignFinishRank(ABRCharacterBase* Character);
    void BroadcastKillFeed(ABRPlayerState* Killer, ABRPlayerState* Victim) const;
};
