#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "BRNetTypes.generated.h"

// ── Gameplay tag declarations (defined in BRCore.cpp) ────────────────────────
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Damage_Apply)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Damage_Zone)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Damage_Zone)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Damage_Collision)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Damage_Weapon)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Fire)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Reload)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_ADS)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Vault)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Parachute)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Dead)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Prone)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Sliding)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_InVehicle)

/**
 * FBRGameplayTags
 * Convenience wrapper — use TAG_* constants directly in code for zero-overhead.
 * This struct exists so legacy code can call FBRGameplayTags::Get().TagName.
 */
struct BRCORE_API FBRGameplayTags
{
    static const FBRGameplayTags& Get()
    {
        static FBRGameplayTags Instance;
        return Instance;
    }

    const FGameplayTag Event_Damage_Apply  = TAG_Event_Damage_Apply;
    const FGameplayTag Event_Damage_Zone   = TAG_Event_Damage_Zone;
    const FGameplayTag Damage_Zone         = TAG_Damage_Zone;
    const FGameplayTag Damage_Collision    = TAG_Damage_Collision;
    const FGameplayTag Damage_Weapon       = TAG_Damage_Weapon;
    const FGameplayTag Ability_Fire        = TAG_Ability_Fire;
    const FGameplayTag Ability_Reload      = TAG_Ability_Reload;
    const FGameplayTag Ability_ADS         = TAG_Ability_ADS;
    const FGameplayTag Ability_Vault       = TAG_Ability_Vault;
    const FGameplayTag Ability_Parachute   = TAG_Ability_Parachute;
    const FGameplayTag State_Dead          = TAG_State_Dead;
    const FGameplayTag State_Prone         = TAG_State_Prone;
    const FGameplayTag State_Sliding       = TAG_State_Sliding;
    const FGameplayTag State_InVehicle     = TAG_State_InVehicle;
};

/**
 * FBRMoveRecord — one buffered client move for prediction reconciliation.
 */
USTRUCT()
struct BRCORE_API FBRMoveRecord
{
    GENERATED_BODY()

    uint32  MoveID          = 0;
    float   ClientTimestamp = 0.f;
    float   DeltaTime       = 0.f;

    UPROPERTY()
    FVector_NetQuantize10 Acceleration = FVector_NetQuantize10::ZeroVector;

    UPROPERTY()
    FVector_NetQuantize ClientPosition = FVector_NetQuantize::ZeroVector;

    FRotator ClientRotation = FRotator::ZeroRotator;
    uint8    CompressedFlags = 0;
};

/** Server correction packet sent to owning client when delta exceeds threshold */
USTRUCT()
struct BRCORE_API FBRServerCorrection
{
    GENERATED_BODY()

    uint32 AckedMoveID = 0;

    UPROPERTY()
    FVector_NetQuantize ServerPosition = FVector_NetQuantize::ZeroVector;

    FRotator ServerRotation  = FRotator::ZeroRotator;
    FVector  ServerVelocity  = FVector::ZeroVector;
};
