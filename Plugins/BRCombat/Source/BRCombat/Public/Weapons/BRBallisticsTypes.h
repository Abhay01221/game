#pragma once

#include "CoreMinimal.h"
#include "BRBallisticsTypes.generated.h"

UENUM(BlueprintType)
enum class EFireMode : uint8
{
    Single    UMETA(DisplayName="Single"),
    Burst     UMETA(DisplayName="Burst (3-round)"),
    FullAuto  UMETA(DisplayName="Full Auto"),
};

UENUM(BlueprintType)
enum class EFireType : uint8
{
    Hitscan   UMETA(DisplayName="Hitscan"),    // AR, SMG, pistol
    Projectile UMETA(DisplayName="Projectile"), // sniper, throwable
};

/** Ballistics tuning for a weapon/caliber — sourced from DataTable */
USTRUCT(BlueprintType)
struct BRCOMBAT_API FBRBallisticsConfig
{
    GENERATED_BODY()

    /** Initial bullet velocity cm/s (100000 = 1000 m/s) */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float MuzzleVelocity = 90000.f;

    /** Drag coefficient — reduces effective range */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float DragCoefficient = 0.001f;

    /** Penetration power — how many surfaces bullet passes through */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    int32 MaxPenetrations = 1;

    /** Damage retained per penetration (0–1) */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float PenetrationDamageRetention = 0.65f;

    /** Fire type: hitscan or simulated projectile */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    EFireType FireType = EFireType::Hitscan;

    /** Max effective hitscan range in cm */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float MaxRange = 100000.f; // 1000m
};

/** Aggregated stat cache rebuilt when attachments change */
USTRUCT(BlueprintType)
struct BRCOMBAT_API FBRWeaponCachedStats
{
    GENERATED_BODY()

    float EffectiveDamage    = 40.f;
    float SpreadBase         = 2.5f;   // degrees
    float SpreadADS          = 0.8f;   // multiplier while ADS
    float RecoilVertScale    = 1.0f;
    float RecoilHorizScale   = 1.0f;
    float ReloadTimeScale    = 1.0f;
    float FireRateMultiplier = 1.0f;
    int32 MagSizeBonus       = 0;

    void Reset()
    {
        EffectiveDamage    = 40.f;
        SpreadBase         = 2.5f;
        SpreadADS          = 0.8f;
        RecoilVertScale    = 1.0f;
        RecoilHorizScale   = 1.0f;
        ReloadTimeScale    = 1.0f;
        FireRateMultiplier = 1.0f;
        MagSizeBonus       = 0;
    }
};

/** Per-attachment stat modifier row (lives in DT_WeaponAttachments) */
USTRUCT(BlueprintType)
struct BRCOMBAT_API FBRAttachmentStatMod
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float DamageDelta        = 0.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float SpreadDelta        = 0.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float RecoilVertDelta    = 0.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float RecoilHorizDelta   = 0.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float ReloadTimeDelta    = 0.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    int32 MagSizeDelta       = 0;
};
