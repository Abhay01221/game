#pragma once

#include "CoreMinimal.h"
#include "BRCore/Data/BRItemDefinition.h"
#include "Weapons/BRBallisticsTypes.h"
#include "GameplayTagContainer.h"
#include "BRWeaponDefinition.generated.h"

class UCurveFloat;
class ABRProjectileBase;

/**
 * UBRWeaponDefinition
 * PrimaryDataAsset that fully describes a weapon — designers edit this,
 * never subclass C++ for tuning.
 */
UCLASS(BlueprintType)
class BRCOMBAT_API UBRWeaponDefinition : public UBRItemDefinition
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon")
    FGameplayTag WeaponTag;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon")
    EFireMode DefaultFireMode = EFireMode::FullAuto;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon")
    FBRBallisticsConfig BallisticsConfig;

    /** Shots per minute */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon", meta=(ClampMin="1"))
    float FireRate = 600.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon", meta=(ClampMin="1"))
    int32 MagSize = 30;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon", meta=(ClampMin="0"))
    int32 MaxAmmo = 120;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon")
    float ReloadTime = 2.5f;

    /** FOV while ADS (0 = use ability default) */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon")
    float ADSFieldOfView = 0.f;

    /** Vertical recoil per shot — X axis = shot index */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon")
    TObjectPtr<UCurveFloat> RecoilPatternCurve;

    /** Damage falloff over distance */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon")
    TObjectPtr<UCurveFloat> BulletDropCurve;

    /** Compatible attachment gameplay tags */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon")
    FGameplayTagContainer AttachmentTags;

    /** Projectile class used when FireType == Projectile */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon")
    TSubclassOf<ABRProjectileBase> ProjectileClass;

    virtual FPrimaryAssetId GetPrimaryAssetId() const override
    {
        return FPrimaryAssetId(TEXT("WeaponDefinition"), GetFName());
    }
};
