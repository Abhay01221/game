#include "Character/ABRCharacterBase.h"

#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "GameplayAbilitySpec.h"
#include "Net/UnrealNetwork.h"

#include "AbilitySystem/UBRAbilitySystemComponent.h"
#include "AbilitySystem/Attributes/UBRBaseAttributeSet.h"
#include "AbilitySystem/Attributes/UBRCombatAttributeSet.h"
#include "BRInventory/Components/UInventoryComponent.h"
#include "BRCombat/Weapons/BRWeaponComponent.h"
#include "Movement/UBRCharacterMovementComponent.h"
#include "BRNetworking/Prediction/UBRNetworkPredictionComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "BRCore/Types/BRNetTypes.h"

// ─────────────────────────────────────────────────────────────────────────────
ABRCharacterBase::ABRCharacterBase(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UBRCharacterMovementComponent>(
          ACharacter::CharacterMovementComponentName))
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    bAlwaysRelevant = false;   // rely on distance relevancy for 100-player scale
    NetUpdateFrequency = 60.f;
    MinNetUpdateFrequency = 15.f;

    // GAS component lives on the character for player-controlled pawns.
    // For AI, the controller would own it — but we keep it here for simplicity
    // and to match PUBG-style (character IS the GAS avatar AND owner).
    AbilitySystemComponent = CreateDefaultSubobject<UBRAbilitySystemComponent>(
        TEXT("AbilitySystemComponent"));
    AbilitySystemComponent->SetIsReplicated(true);
    // Mixed replication: abilities replicate to owner, cues to all
    AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

    BaseAttributeSet   = CreateDefaultSubobject<UBRBaseAttributeSet>(TEXT("BaseAttributeSet"));
    CombatAttributeSet = CreateDefaultSubobject<UBRCombatAttributeSet>(TEXT("CombatAttributeSet"));

    InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComponent"));
    InventoryComponent->SetIsReplicated(true);

    WeaponComponent = CreateDefaultSubobject<UWeaponComponent>(TEXT("WeaponComponent"));
    WeaponComponent->SetIsReplicated(true);

    NetworkPredictionComponent = CreateDefaultSubobject<UBRNetworkPredictionComponent>(
        TEXT("NetworkPredictionComponent"));
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::BeginPlay()
{
    Super::BeginPlay();

    if (AbilitySystemComponent)
    {
        BindAttributeDelegates();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

// ─────────────────────────────────────────────────────────────────────────────
// Called server-side when a controller possesses this pawn
void ABRCharacterBase::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);

    if (AbilitySystemComponent)
    {
        AbilitySystemComponent->InitAbilityActorInfo(this, this);
        InitializeAttributes();
        InitializeAbilities();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Called on clients when PlayerState replicates
void ABRCharacterBase::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();

    if (AbilitySystemComponent)
    {
        AbilitySystemComponent->InitAbilityActorInfo(this, this);
        BindAttributeDelegates();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
UAbilitySystemComponent* ABRCharacterBase::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent;
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::InitializeAttributes()
{
    if (!AbilitySystemComponent || !DefaultAttributeEffect) return;

    FGameplayEffectContextHandle Context =
        AbilitySystemComponent->MakeEffectContext();
    Context.AddSourceObject(this);

    FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(
        DefaultAttributeEffect, 1.f, Context);

    if (Spec.IsValid())
    {
        AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::InitializeAbilities()
{
    if (!HasAuthority() || bAbilitiesInitialized) return;

    for (TSubclassOf<UGameplayAbility>& AbilityClass : DefaultAbilities)
    {
        if (AbilityClass)
        {
            AbilitySystemComponent->GiveAbility(
                FGameplayAbilitySpec(AbilityClass, 1,
                    INDEX_NONE, this));
        }
    }
    bAbilitiesInitialized = true;
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::ClearAbilities()
{
    if (!HasAuthority() || !AbilitySystemComponent) return;
    AbilitySystemComponent->ClearAllAbilities();
    bAbilitiesInitialized = false;
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::ApplyDamage(float DamageAmount, AActor* DamageCauser,
                                    const FGameplayTagContainer& DamageTags)
{
    // Damage application always goes through GAS — this satisfies IBRDamageable
    // but the real path is: GE execution -> attribute change -> HandleDeath()
    // Direct callers (zone, fall damage) build a GE spec and apply it here.
    if (!AbilitySystemComponent) return;

    // Intentionally minimal: real weapon damage flows via BRGA_FireWeapon -> GE
    // This path is for non-ability damage sources (zone, explosion radius, etc.)
    FGameplayEventData Payload;
    Payload.Instigator    = DamageCauser;
    Payload.EventMagnitude = DamageAmount;
    Payload.TargetTags     = DamageTags;

    UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
        this,
        FBRGameplayTags::Get().Event_Damage_Apply,
        Payload);
}

// ─────────────────────────────────────────────────────────────────────────────
bool ABRCharacterBase::IsAlive() const
{
    return !bIsDead;
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::HandleDeath(AActor* Killer)
{
    if (!HasAuthority() || bIsDead) return;

    bIsDead = true;
    OnRep_bIsDead();   // call locally on server too

    ClearAbilities();

    // Detach controller so it can transition to spectator
    if (AController* C = GetController())
    {
        C->UnPossess();
    }

    OnCharacterDied.Broadcast(this, Killer);

    // Let GameMode handle cleanup (award kills, check win condition).
    // Use base class cast to avoid circular BRCharacter→BRGameplay dependency.
    if (AGameModeBase* GM = GetWorld()->GetAuthGameMode<AGameModeBase>())
    {
        // GameMode listens to OnCharacterDied delegate — no direct call needed.
        // BRBattleRoyaleGameMode binds to this delegate in PostLogin.
        (void)GM;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::OnRep_bIsDead()
{
    if (bIsDead)
    {
        // Enable ragdoll on all clients
        GetMesh()->SetSimulatePhysics(true);
        GetMesh()->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::OnRep_EquippedWeapon()
{
    // Cosmetic attach on simulated proxies — no logic
    if (EquippedWeapon)
    {
        EquippedWeapon->AttachToComponent(GetMesh(),
            FAttachmentTransformRules::SnapToTargetNotIncludingScale,
            TEXT("WeaponSocket_R"));
    }
}

// ─────────────────────────────────────────────────────────────────────────────
float ABRCharacterBase::GetHealth() const
{
    return BaseAttributeSet ? BaseAttributeSet->GetHealth() : 0.f;
}

float ABRCharacterBase::GetMaxHealth() const
{
    return BaseAttributeSet ? BaseAttributeSet->GetMaxHealth() : 0.f;
}

float ABRCharacterBase::GetShield() const
{
    return BaseAttributeSet ? BaseAttributeSet->GetShield() : 0.f;
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::BindAttributeDelegates()
{
    if (!AbilitySystemComponent) return;

    AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
        UBRBaseAttributeSet::GetHealthAttribute())
        .AddLambda([this](const FOnAttributeChangeData& Data)
        {
            OnHealthChanged.Broadcast(Data.NewValue,
                BaseAttributeSet->GetMaxHealth());
        });

    AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
        UBRBaseAttributeSet::GetShieldAttribute())
        .AddLambda([this](const FOnAttributeChangeData& Data)
        {
            OnShieldChanged.Broadcast(Data.NewValue,
                BaseAttributeSet->GetMaxShield());
        });
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRCharacterBase::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ABRCharacterBase, bIsDead);
    DOREPLIFETIME_CONDITION(ABRCharacterBase, EquippedWeapon, COND_None);
}
