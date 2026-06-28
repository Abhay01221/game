#pragma once

#include "CoreMinimal.h"
#include "BRCoreTypes.generated.h"

/** Top-level match lifecycle phases — replicated via ABRGameState */
UENUM(BlueprintType)
enum class EBRMatchState : uint8
{
    WaitingForPlayers  UMETA(DisplayName="Waiting For Players"),
    LobbyCountdown     UMETA(DisplayName="Lobby Countdown"),
    DropPhase          UMETA(DisplayName="Drop Phase"),
    InProgress         UMETA(DisplayName="In Progress"),
    EndGame            UMETA(DisplayName="End Game"),
};

/** Safe zone lifecycle phases */
UENUM(BlueprintType)
enum class EZonePhase : uint8
{
    Waiting   UMETA(DisplayName="Waiting"),
    Shrinking UMETA(DisplayName="Shrinking"),
    Final     UMETA(DisplayName="Final"),
};

/** Loot quality tiers — used to select from different loot tables */
UENUM(BlueprintType)
enum class ELootTier : uint8
{
    Common    UMETA(DisplayName="Common"),
    Uncommon  UMETA(DisplayName="Uncommon"),
    Rare      UMETA(DisplayName="Rare"),
    Military  UMETA(DisplayName="Military"),
    AirDrop   UMETA(DisplayName="Air Drop"),
};

/** One phase of zone configuration */
USTRUCT(BlueprintType)
struct BRCORE_API FBRZonePhaseData
{
    GENERATED_BODY()

    /** Seconds before this phase begins shrinking */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float WaitTime = 120.f;

    /** Seconds the zone takes to shrink to FinalRadius */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float ShrinkTime = 120.f;

    /** Radius after this phase completes (cm) */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float FinalRadius = 50000.f;

    /** Starting radius at the beginning of phase (set from previous phase's final) */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float StartRadius = 150000.f;

    /** Damage per tick while outside zone */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float DamagePerTick = 5.f;
};

/** One entry in a loot table */
USTRUCT(BlueprintType)
struct BRCORE_API FBRLootEntry
{
    GENERATED_BODY()

    /** Gameplay tag identifying the item (matches ItemDefinition.ItemTag) */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FGameplayTag ItemTag;

    /** Relative spawn weight — higher = more likely */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float SpawnWeight = 1.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(ClampMin="1"))
    int32 MinCount = 1;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(ClampMin="1"))
    int32 MaxCount = 1;
};

/** Replicated kill feed entry */
USTRUCT(BlueprintType)
struct BRCORE_API FBRKillFeedEntry
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    FString KillerName;

    UPROPERTY(BlueprintReadOnly)
    FString VictimName;

    UPROPERTY(BlueprintReadOnly)
    float Timestamp = 0.f;
};

/** Validated hit result sent from client to server */
USTRUCT()
struct BRCORE_API FBRClientHitResult
{
    GENERATED_BODY()

    UPROPERTY()
    TWeakObjectPtr<AActor> TargetActor;

    UPROPERTY()
    FName HitBoneName;

    UPROPERTY()
    FVector_NetQuantize HitLocation;

    UPROPERTY()
    FVector_NetQuantize ClientPosition;

    UPROPERTY()
    float ClientTimestamp = 0.f;

    UPROPERTY()
    FGameplayTag WeaponTag;
};
