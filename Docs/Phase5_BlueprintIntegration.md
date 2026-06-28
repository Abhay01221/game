# Phase 5 — Blueprint Integration Reference

## Core Rule
**C++ owns logic. Blueprint owns visuals, assets, and montage references.**
No gameplay math, no state writes, no network calls in Blueprint.

---

## What Lives Where

| System | C++ | Blueprint |
|---|---|---|
| Character logic | ABRCharacterBase | BP_PlayerCharacter — sets mesh, spring arm, camera |
| GAS abilities | UBRGA_* base class | GA_FireWeapon_AR, GA_Reload_AR — assign montage/cue assets |
| Attribute set | UBRBaseAttributeSet | none |
| Movement | UBRCharacterMovementComponent | none |
| HUD data binding | UBRHUDWidget (all delegate wiring) | WBP_HUD — UMG layout only |
| Inventory screen | UBRInventoryScreenWidget base | WBP_Inventory — grid drag/drop UMG |
| Animation logic | UBRAnimInstance (all variables) | ABP_Character — state machine + blend spaces |
| Weapons | AWeaponBase + UWeaponComponent | BP_Weapon_AK — mesh, socket names, SFX asset refs |
| Vehicles | ABRVehicleBase | BP_Vehicle_UAZ — Chaos wheel setup, mesh |
| GameplayCues | Registered in C++ | GC_Notify_MuzzleFlash — Niagara + MetaSound |
| Zone VFX | ASafeZoneManager (data only) | BP_ZoneVisualizer — reads ABRGameState delegates |

---

## Animation Blueprint State Machine Layout

```
ABP_Character
│
├── Locomotion State Machine
│   ├── Idle
│   │   └── → Move  (Speed > 10)
│   ├── Move     ← BlendSpace2D (Speed, Direction)
│   │   ├── → Idle       (Speed < 10)
│   │   ├── → Crouch     (bIsCrouching)
│   │   ├── → Prone      (bIsProne)
│   │   └── → Slide      (bIsSliding)
│   ├── Crouch   ← BlendSpace1D (Speed)
│   ├── Prone    ← BlendSpace1D (Speed, capped at ProneMaxSpeed)
│   ├── Slide    ← Single montage, exit → Crouch
│   ├── Jump     ← bIsInAir entry
│   ├── Fall     ← bIsInAir sustained
│   └── Land     ← !bIsInAir, transition back to Move/Idle
│
├── Parachute State Machine  (overlay layer)
│   ├── None
│   └── Parachuting   (bIsParachuting)
│       └── → None on landing
│
├── UpperBody Additive Layer  (per-bone additive, does not affect legs)
│   ├── AimOffset BlendSpace  (AimPitch, AimYaw)
│   ├── Recoil Additive       (RecoilRotation applied to spine_03)
│   └── IK: Left Hand         (LeftHandIKTransform → Two Bone IK)
│
├── Combat Overlay State Machine
│   ├── Unarmed
│   ├── Rifle    ← weapon tag check
│   ├── Pistol
│   └── Melee
│
└── Full Body Override Slots
    ├── Vault montage slot   (bIsVaulting — root motion)
    ├── Death slot           (bIsDead — ragdoll transition montage)
    └── Vehicle seat slot    (bIsInVehicle — seated pose per seat index)
```

**Rule:** Every transition reads a `bool` or `float` from `UBRAnimInstance`.
Never call functions or cast inside the Anim BP graph.

---

## GameplayCue Setup

```
Cue Tag                     Notify Class           Assets configured in BP
────────────────────────────────────────────────────────────────────────────
GameplayCue.Weapon.Fire     GCN_WeaponFire         Niagara: NS_MuzzleFlash
                                                    MetaSound: MS_GunShot
GameplayCue.Weapon.Impact   GCN_BulletImpact       Niagara: NS_BulletSparks
                                                    Decal: D_BulletHole
GameplayCue.Character.Hit   GCN_HitReaction        Montage: AM_HitReact
GameplayCue.Vehicle.Explode GCN_VehicleExplosion   Niagara: NS_Explosion
                                                    MetaSound: MS_Explosion
GameplayCue.Zone.Damage     GCN_ZoneDamage         PostProcess: PP_ZoneOverlay
```

Cues are registered automatically via `UGameplayCueManager` asset scan.
Set scan path in `DefaultGame.ini`:
```ini
[/Script/GameplayAbilities.AbilitySystemGlobals]
GameplayCueNotifyPaths=/Game/GAS/GameplayCues
```

---

## Event Dispatcher Pattern for UI

```
C++ (fires event)                Blueprint (handles visuals)
─────────────────                ──────────────────────────
ABRCharacterBase::
  OnHealthChanged          ───►  WBP_HUD::OnHealthChanged()
  OnShieldChanged          ───►    → animate health bar lerp
  OnCharacterDied          ───►  WBP_HUD::OnLocalPlayerDied()
                                   → show death screen widget
UWeaponComponent::
  OnWeaponFired            ───►  WBP_HUD::OnAmmoChanged()
  OnWeaponEquipped         ───►    → swap weapon icon
ABRGameState::
  OnAliveCountChanged      ───►  WBP_HUD::OnAliveCountChanged()
  OnZoneStateChanged       ───►    → update minimap circle
  OnKillFeedUpdated        ───►  WBP_KillFeed::AddEntry()
UInventoryComponent::
  OnItemAdded              ───►  WBP_Inventory::RefreshSlot()
  OnWeightChanged          ───►    → update weight bar color
```

**Rule:** UI never reads values on Tick. It only updates on delegate fire.

---

## GAS Ability — C++ vs Blueprint Breakdown

```
GA_FireWeapon_AR  (Blueprint child of UBRGA_FireWeapon)
├── Assign: AmmoCostEffect    → GE_AmmoCost_Rifle
├── Assign: DamageEffect      → GE_Damage_Base
├── Assign: MuzzleCueTag      → GameplayCue.Weapon.Fire
└── Assign: FiringStateTag    → State.Firing

GA_Reload_AR  (Blueprint child of UBRGA_Reload)
├── Assign: ReloadMontage     → AM_Reload_Rifle
└── Assign: ReloadingTag      → State.Reloading

GA_ADS  (Blueprint child of UBRGA_ADS)
├── Assign: ADSEffect         → GE_ADS_Active
└── Assign: ADSFieldOfView    → 55.0 (iron sights)

GA_ADS_4x  (another Blueprint child of UBRGA_ADS)
└── Assign: ADSFieldOfView    → 20.0 (4x scope)
```

---

## Enhanced Input Binding (C++ → Blueprint config)

```cpp
// BRInputConfig.h — DataAsset set in BP_PlayerCharacter defaults
UPROPERTY(EditDefaultsOnly)
TMap<TObjectPtr<UInputAction>, FGameplayTag> AbilityInputMap;
// e.g. IA_Fire → Ability.Combat.Fire
//      IA_ADS  → Ability.Combat.ADS
//      IA_Reload → Ability.Combat.Reload
//      IA_Vault  → Ability.Movement.Vault
//      IA_Prone  → Ability.Movement.Prone
```

`ABRPlayerCharacter::SetupPlayerInputComponent` iterates the map and calls
`UBRAbilitySystemComponent::BindAbilityActivationToInputComponent` —
**never bind inputs in Blueprint.**

---

## Minimap / Zone Circle (Blueprint-only visual)

```
BP_ZoneVisualizer  (placed in level, ticks at 5Hz)
├── OnConstruction: bind to ABRGameState::OnZoneStateChanged
├── Event OnZoneStateChanged(Center, Radius, NextCenter, NextRadius)
│   ├── Update dynamic material parameter "ZoneCenter" on M_ZoneCircle
│   ├── Update "ZoneRadius" parameter
│   └── Lerp NextZone preview circle opacity
└── No C++ involvement — pure cosmetic Blueprint consumer
```

---

## Gameplay Tags Hierarchy (DefaultGameplayTags.ini)

```
Ability
  Combat
    Fire
    Reload
    ADS
    Melee
  Movement
    Vault
    Prone
    Slide
    Parachute
  Vehicle
    Enter
    Exit

State
  Dead
  Reloading
  Firing
  Prone
  Sliding
  InVehicle
    Driver
    Passenger

Data
  Damage
  Heal

AnimNotify
  ReloadCommit
  VaultApex
  FootstepLeft
  FootstepRight

GameplayCue
  Weapon
    Fire
    Impact
    Reload
  Character
    Hit
    Death
    Heal
  Vehicle
    Explode
    Enter
  Zone
    Damage
```
