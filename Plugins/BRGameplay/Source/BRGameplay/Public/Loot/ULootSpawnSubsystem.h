#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/StreamableManager.h"
#include "GameplayTagContainer.h"
#include "BRCore/Types/BRCoreTypes.h"
#include "ULootSpawnSubsystem.generated.h"

class UBRLootTableDefinition;
class ABRPickupActor;
struct FBRLootEntry;

/** Spawned loot result — returned async after probability solve */
USTRUCT()
struct BRGAMEPLAY_API FBRLootSpawnResult
{
    GENERATED_BODY()

    FVector WorldLocation   = FVector::ZeroVector;
    FGameplayTag ItemTag;
    int32 Quantity          = 1;
    ELootTier Tier          = ELootTier::Common;
};

/** One scatter point read from level (placed actors or procedural grid) */
USTRUCT()
struct BRGAMEPLAY_API FBRLootSpawnPoint
{
    GENERATED_BODY()

    FVector Location        = FVector::ZeroVector;
    ELootTier AllowedTier   = ELootTier::Common;
    bool bOccupied          = false;
};

/**
 * ULootSpawnSubsystem
 * Async loot scatter system: solves probability tables off the game thread,
 * then batch-spawns pickup actors on the server.
 * Never runs on clients — all loot actors replicate via normal actor replication.
 */
UCLASS()
class BRGAMEPLAY_API ULootSpawnSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // ── Bootstrap ────────────────────────────────────────────────────
    /**
     * Async-loads all LootTableDefinition assets into memory.
     * Call during InitGame so assets are ready when match starts.
     */
    void PrewarmLootTables();

    /**
     * Scatter initial loot across all registered spawn points.
     * Called by GameMode when Phase_BeginMainGame fires.
     */
    void SpawnInitialLoot();

    /**
     * Spawn an air-drop crate at the given world location.
     * Uses ELootTier::AirDrop table.
     */
    void SpawnAirDrop(const FVector& Location);

    // ── Spawn point registry ─────────────────────────────────────────
    /** Loot spawn volume actors register themselves here at BeginPlay */
    void RegisterSpawnPoint(const FBRLootSpawnPoint& Point);

    /** Mark a spawn point as cleared (pickup collected) */
    void MarkSpawnPointOccupied(const FVector& Location, bool bOccupied);

    // ── Runtime respawn ───────────────────────────────────────────────
    /**
     * Respawn loot at a specific cleared point after RespawnDelay.
     * Used for supply boxes that refill mid-game.
     */
    void RequestRespawnAt(const FVector& Location, float RespawnDelay);

protected:
    // ── Config ────────────────────────────────────────────────────────

    /** Fraction of available spawn points to fill at match start (0–1) */
    UPROPERTY(Config)
    float InitialFillFraction = 0.75f;

    /** Max pickup actors spawned per frame to avoid hitching */
    UPROPERTY(Config)
    int32 SpawnBatchSize = 20;

    /** Delay between batch spawns in seconds */
    UPROPERTY(Config)
    float SpawnBatchInterval = 0.05f;

private:
    // ── Asset handles ─────────────────────────────────────────────────
    TArray<TSharedPtr<FStreamableHandle>> LoadHandles;

    /** Cached loot tables keyed by tier */
    TMap<ELootTier, TObjectPtr<UBRLootTableDefinition>> LootTablesByTier;

    // ── Spawn point data ──────────────────────────────────────────────
    TArray<FBRLootSpawnPoint> SpawnPoints;

    // ── Probability solver (runs on task graph thread) ────────────────
    /** Solve which items spawn at which points — returns array of results */
    TArray<FBRLootSpawnResult> SolveLootDistribution(ELootTier Tier,
                                                      int32 Count) const;

    /** Weighted random pick from a loot table */
    const FBRLootEntry* PickWeightedEntry(
        const UBRLootTableDefinition* Table) const;

    // ── Batch spawn state ─────────────────────────────────────────────
    TArray<FBRLootSpawnResult> PendingSpawns;
    int32 SpawnBatchCursor = 0;
    FTimerHandle BatchSpawnHandle;

    void TickBatchSpawn();
    void SpawnSinglePickup(const FBRLootSpawnResult& Result);

    // ── Async load callback ───────────────────────────────────────────
    void OnLootTablesLoaded();

    bool bTablesLoaded = false;
};
