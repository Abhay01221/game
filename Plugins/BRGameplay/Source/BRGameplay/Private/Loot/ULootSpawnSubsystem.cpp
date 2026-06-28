#include "Loot/ULootSpawnSubsystem.h"

#include "Engine/World.h"
#include "Engine/AssetManager.h"
#include "TimerManager.h"
#include "Async/Async.h"
#include "Math/RandomStream.h"

#include "BRInventory/Data/BRLootTableDefinition.h"
#include "BRInventory/Actors/ABRPickupActor.h"
#include "BRInventory/Items/UBRItemInstance.h"
#include "BRCore/Types/BRCoreTypes.h"

// ─────────────────────────────────────────────────────────────────────────────
void ULootSpawnSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
}

void ULootSpawnSubsystem::Deinitialize()
{
    // Release streamable handles — assets unload when match ends
    for (auto& Handle : LoadHandles)
    {
        if (Handle.IsValid()) Handle->ReleaseHandle();
    }
    LoadHandles.Empty();
    Super::Deinitialize();
}

// ─────────────────────────────────────────────────────────────────────────────
void ULootSpawnSubsystem::PrewarmLootTables()
{
    UAssetManager& AM = UAssetManager::Get();

    // Request all LootTable primary assets
    TArray<FPrimaryAssetId> AssetIds;
    AM.GetPrimaryAssetIdList(TEXT("LootTable"), AssetIds);

    if (AssetIds.IsEmpty())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("ULootSpawnSubsystem: No LootTable assets found."));
        return;
    }

    // Convert to soft object paths for bulk load
    TArray<FSoftObjectPath> Paths;
    for (const FPrimaryAssetId& Id : AssetIds)
    {
        FSoftObjectPath Path = AM.GetPrimaryAssetPath(Id);
        if (Path.IsValid()) Paths.Add(Path);
    }

    FStreamableDelegate OnLoaded = FStreamableDelegate::CreateUObject(
        this, &ULootSpawnSubsystem::OnLootTablesLoaded);

    TSharedPtr<FStreamableHandle> Handle =
        AM.GetStreamableManager().RequestAsyncLoad(Paths, OnLoaded);

    LoadHandles.Add(Handle);
}

// ─────────────────────────────────────────────────────────────────────────────
void ULootSpawnSubsystem::OnLootTablesLoaded()
{
    UAssetManager& AM = UAssetManager::Get();

    TArray<FPrimaryAssetId> AssetIds;
    AM.GetPrimaryAssetIdList(TEXT("LootTable"), AssetIds);

    for (const FPrimaryAssetId& Id : AssetIds)
    {
        if (UBRLootTableDefinition* Table =
            Cast<UBRLootTableDefinition>(AM.GetPrimaryAssetObject(Id)))
        {
            LootTablesByTier.Add(Table->Tier, Table);
        }
    }

    bTablesLoaded = true;
    UE_LOG(LogTemp, Log, TEXT("ULootSpawnSubsystem: %d loot tables loaded."),
           LootTablesByTier.Num());
}

// ─────────────────────────────────────────────────────────────────────────────
void ULootSpawnSubsystem::SpawnInitialLoot()
{
    if (!bTablesLoaded)
    {
        UE_LOG(LogTemp, Error,
            TEXT("ULootSpawnSubsystem: SpawnInitialLoot called before tables loaded!"));
        return;
    }

    PendingSpawns.Empty();
    SpawnBatchCursor = 0;

    // Shuffle spawn points for random distribution
    TArray<FBRLootSpawnPoint*> Shuffled;
    for (FBRLootSpawnPoint& SP : SpawnPoints)
    {
        if (!SP.bOccupied) Shuffled.Add(&SP);
    }

    // Fisher-Yates shuffle
    FRandomStream RNG(FMath::Rand());
    for (int32 i = Shuffled.Num() - 1; i > 0; --i)
    {
        int32 j = RNG.RandRange(0, i);
        Shuffled.Swap(i, j);
    }

    const int32 FillCount = FMath::FloorToInt(
        Shuffled.Num() * InitialFillFraction);

    // Async: solve probability tables on task graph, then enqueue spawns
    // Capture by value — subsystem outlives the task
    TWeakObjectPtr<ULootSpawnSubsystem> WeakThis(this);

    AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,
    [WeakThis, FillCount, Shuffled = MoveTemp(Shuffled)]()
    {
        if (!WeakThis.IsValid()) return;

        TArray<FBRLootSpawnResult> Results;
        Results.Reserve(FillCount);

        for (int32 i = 0; i < FillCount && i < Shuffled.Num(); ++i)
        {
            const FBRLootSpawnPoint* SP = Shuffled[i];
            TArray<FBRLootSpawnResult> Solved =
                WeakThis->SolveLootDistribution(SP->AllowedTier, 1);

            if (Solved.IsValidIndex(0))
            {
                FBRLootSpawnResult& R = Solved[0];
                R.WorldLocation = SP->Location;
                Results.Add(R);
            }
        }

        // Return to game thread for actor spawning
        AsyncTask(ENamedThreads::GameThread,
        [WeakThis, Results = MoveTemp(Results)]()
        {
            if (!WeakThis.IsValid()) return;

            WeakThis->PendingSpawns = Results;
            WeakThis->SpawnBatchCursor = 0;

            // Kick off batch spawn timer
            if (UWorld* World = WeakThis->GetGameInstance()->GetWorld())
            {
                World->GetTimerManager().SetTimer(
                    WeakThis->BatchSpawnHandle,
                    WeakThis.Get(),
                    &ULootSpawnSubsystem::TickBatchSpawn,
                    WeakThis->SpawnBatchInterval,
                    true);
            }
        });
    });
}

// ─────────────────────────────────────────────────────────────────────────────
void ULootSpawnSubsystem::TickBatchSpawn()
{
    if (SpawnBatchCursor >= PendingSpawns.Num())
    {
        if (UWorld* World = GetGameInstance()->GetWorld())
        {
            World->GetTimerManager().ClearTimer(BatchSpawnHandle);
        }
        PendingSpawns.Empty();
        return;
    }

    const int32 End = FMath::Min(
        SpawnBatchCursor + SpawnBatchSize, PendingSpawns.Num());

    for (int32 i = SpawnBatchCursor; i < End; ++i)
    {
        SpawnSinglePickup(PendingSpawns[i]);
    }

    SpawnBatchCursor = End;
}

// ─────────────────────────────────────────────────────────────────────────────
void ULootSpawnSubsystem::SpawnSinglePickup(const FBRLootSpawnResult& Result)
{
    UWorld* World = GetGameInstance()->GetWorld();
    if (!World) return;

    // Build an item instance from the tag — UBRItemInstance resolves
    // definition via Asset Manager
    UBRItemInstance* Instance = NewObject<UBRItemInstance>(World);
    if (!Instance) return;

    if (!Instance->InitFromTag(Result.ItemTag)) return;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    if (ABRPickupActor* Pickup = World->SpawnActor<ABRPickupActor>(
        ABRPickupActor::StaticClass(),
        Result.WorldLocation + FVector(0, 0, 30.f),
        FRotator::ZeroRotator,
        Params))
    {
        Pickup->InitPickup(Instance, Result.Quantity);
        MarkSpawnPointOccupied(Result.WorldLocation, true);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ULootSpawnSubsystem::SpawnAirDrop(const FVector& Location)
{
    FBRLootSpawnResult Result;
    Result.WorldLocation = Location;
    Result.Tier = ELootTier::AirDrop;

    TArray<FBRLootSpawnResult> Items = SolveLootDistribution(ELootTier::AirDrop, 6);
    for (FBRLootSpawnResult& Item : Items)
    {
        Item.WorldLocation = Location + FVector(
            FMath::RandRange(-80.f, 80.f),
            FMath::RandRange(-80.f, 80.f),
            0.f);
        SpawnSinglePickup(Item);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ULootSpawnSubsystem::RegisterSpawnPoint(const FBRLootSpawnPoint& Point)
{
    SpawnPoints.Add(Point);
}

// ─────────────────────────────────────────────────────────────────────────────
void ULootSpawnSubsystem::MarkSpawnPointOccupied(const FVector& Location,
                                                   bool bOccupied)
{
    for (FBRLootSpawnPoint& SP : SpawnPoints)
    {
        if (SP.Location.Equals(Location, 10.f))
        {
            SP.bOccupied = bOccupied;
            return;
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ULootSpawnSubsystem::RequestRespawnAt(const FVector& Location,
                                            float RespawnDelay)
{
    TWeakObjectPtr<ULootSpawnSubsystem> WeakThis(this);

    if (UWorld* World = GetGameInstance()->GetWorld())
    {
        FTimerHandle RespawnHandle;
        World->GetTimerManager().SetTimer(RespawnHandle,
            [WeakThis, Location]()
            {
                if (!WeakThis.IsValid()) return;
                WeakThis->MarkSpawnPointOccupied(Location, false);

                FBRLootSpawnPoint SP;
                SP.Location    = Location;
                SP.AllowedTier = ELootTier::Common;
                SP.bOccupied   = false;

                TArray<FBRLootSpawnResult> Items =
                    WeakThis->SolveLootDistribution(ELootTier::Common, 1);
                if (Items.IsValidIndex(0))
                {
                    Items[0].WorldLocation = Location;
                    WeakThis->SpawnSinglePickup(Items[0]);
                }
            },
            RespawnDelay, false);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
TArray<FBRLootSpawnResult> ULootSpawnSubsystem::SolveLootDistribution(
    ELootTier Tier, int32 Count) const
{
    TArray<FBRLootSpawnResult> Results;

    const UBRLootTableDefinition* const* TablePtr = LootTablesByTier.Find(Tier);
    if (!TablePtr || !(*TablePtr)) return Results;

    const UBRLootTableDefinition* Table = *TablePtr;
    Results.Reserve(Count);

    for (int32 i = 0; i < Count; ++i)
    {
        if (const FBRLootEntry* Entry = PickWeightedEntry(Table))
        {
            FBRLootSpawnResult Result;
            Result.ItemTag  = Entry->ItemTag;
            Result.Quantity = FMath::RandRange(Entry->MinCount, Entry->MaxCount);
            Result.Tier     = Tier;
            Results.Add(Result);
        }
    }

    return Results;
}

// ─────────────────────────────────────────────────────────────────────────────
const FBRLootEntry* ULootSpawnSubsystem::PickWeightedEntry(
    const UBRLootTableDefinition* Table) const
{
    if (!Table || Table->Entries.IsEmpty()) return nullptr;

    // Sum total weight
    float TotalWeight = 0.f;
    for (const FBRLootEntry& Entry : Table->Entries)
    {
        TotalWeight += Entry.SpawnWeight;
    }

    if (TotalWeight <= 0.f) return nullptr;

    // Pick random point on the weight line
    float Roll = FMath::FRandRange(0.f, TotalWeight);
    for (const FBRLootEntry& Entry : Table->Entries)
    {
        Roll -= Entry.SpawnWeight;
        if (Roll <= 0.f)
        {
            return &Entry;
        }
    }

    return &Table->Entries.Last();
}
