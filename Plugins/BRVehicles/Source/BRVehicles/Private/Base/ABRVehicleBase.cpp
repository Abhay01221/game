#include "Base/ABRVehicleBase.h"

#include "Net/UnrealNetwork.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameplayTagContainer.h"

#include "Base/UBRVehicleSeatComponent.h"
#include "BRCharacter/Character/ABRCharacterBase.h"
#include "BRCore/Types/BRNetTypes.h"
#include "Data/BRVehicleDefinition.h"

// ─────────────────────────────────────────────────────────────────────────────
ABRVehicleBase::ABRVehicleBase(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    NetUpdateFrequency = 60.f;

    SeatComponent = CreateDefaultSubobject<UBRVehicleSeatComponent>(
        TEXT("SeatComponent"));
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRVehicleBase::BeginPlay()
{
    Super::BeginPlay();

    CurrentHealth = MaxHealthPoints;

    // Initialize seat array
    Occupants.SetNum(SeatCount);

    // Wire collision damage
    GetMesh()->OnComponentHit.AddDynamic(this, &ABRVehicleBase::OnVehicleHit);

    ConfigureChaosVehicle();
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRVehicleBase::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRVehicleBase::ApplyDamage(float DamageAmount, AActor* DamageCauser,
                                  const FGameplayTagContainer& DamageTags)
{
    if (!HasAuthority() || bIsDestroyed) return;

    CurrentHealth -= DamageAmount;
    CurrentHealth = FMath::Max(0.f, CurrentHealth);

    if (CurrentHealth <= 0.f)
    {
        HandleDestruction();
    }
}

bool ABRVehicleBase::IsAlive() const
{
    return !bIsDestroyed;
}

// ─────────────────────────────────────────────────────────────────────────────
int32 ABRVehicleBase::TryEnterVehicle(ABRCharacterBase* Character)
{
    if (!HasAuthority() || !Character || bIsDestroyed) return -1;

    // Find first empty seat
    for (int32 i = 0; i < Occupants.Num(); ++i)
    {
        if (!Occupants[i])
        {
            Occupants[i] = Character;

            // Attach character mesh to seat socket, hide their capsule
            const FName SeatSocket = SeatComponent->GetSeatSocket(i);
            Character->AttachToComponent(GetMesh(),
                FAttachmentTransformRules::SnapToTargetNotIncludingScale,
                SeatSocket);
            Character->GetCapsuleComponent()->SetCollisionEnabled(
                ECollisionEnabled::NoCollision);

            // If driver seat (index 0), possess vehicle
            if (i == 0)
            {
                if (AController* PC = Character->GetController())
                {
                    PC->Possess(this);
                }
            }

            OnOccupantEntered.Broadcast(Character, i);
            return i;
        }
    }
    return -1;  // no free seat
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRVehicleBase::ExitVehicle(ABRCharacterBase* Character)
{
    if (!HasAuthority() || !Character) return;

    for (int32 i = 0; i < Occupants.Num(); ++i)
    {
        if (Occupants[i] == Character)
        {
            Occupants[i] = nullptr;

            // Detach, re-enable collision
            Character->DetachFromActor(
                FDetachmentTransformRules::KeepWorldTransform);
            Character->GetCapsuleComponent()->SetCollisionEnabled(
                ECollisionEnabled::QueryAndPhysics);

            // Restore player control
            if (i == 0)
            {
                if (AController* PC = GetController())
                {
                    PC->Possess(Character);
                }
            }

            // Place character beside vehicle door
            const FVector ExitOffset = GetActorRightVector() * 150.f
                                     + FVector(0, 0, 50.f);
            Character->SetActorLocation(GetActorLocation() + ExitOffset,
                false, nullptr, ETeleportType::TeleportPhysics);

            OnOccupantExited.Broadcast(Character, i);
            return;
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRVehicleBase::EjectAllOccupants()
{
    for (TObjectPtr<ABRCharacterBase>& Occupant : Occupants)
    {
        if (Occupant)
        {
            ExitVehicle(Occupant.Get());
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
bool ABRVehicleBase::HasDriver() const
{
    return Occupants.IsValidIndex(0) && Occupants[0] != nullptr;
}

ABRCharacterBase* ABRVehicleBase::GetDriver() const
{
    return (Occupants.IsValidIndex(0)) ? Occupants[0].Get() : nullptr;
}

bool ABRVehicleBase::IsSeatOccupied(int32 SeatIndex) const
{
    return Occupants.IsValidIndex(SeatIndex) && Occupants[SeatIndex] != nullptr;
}

float ABRVehicleBase::GetMaxHealth() const
{
    return MaxHealthPoints;
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRVehicleBase::HandleDestruction()
{
    if (bIsDestroyed) return;
    bIsDestroyed = true;

    EjectAllOccupants();

    // Apply explosion damage to nearby characters
    TArray<AActor*> IgnoredActors;
    IgnoredActors.Add(this);
    UGameplayStatics::ApplyRadialDamage(
        GetWorld(),
        ExplosionDamage,
        GetActorLocation(),
        ExplosionDamageRadius,
        nullptr,   // damage type — GAS handles it via event
        IgnoredActors,
        this,
        nullptr,
        true);

    PlayDestructionEffects();
    OnVehicleDestroyed.Broadcast(this);

    // Disable movement
    if (UChaosWheeledVehicleMovementComponent* VehicleMC =
        GetChaosVehicleMovement())
    {
        VehicleMC->SetThrottleInput(0.f);
        VehicleMC->SetBrakeInput(1.f);
    }

    // Schedule actor destruction after effects settle
    SetLifeSpan(8.f);
}

void ABRVehicleBase::PlayDestructionEffects()
{
    // Override in subclasses to play Niagara explosion, sound, decal
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRVehicleBase::OnVehicleHit(UPrimitiveComponent* HitComp,
    AActor* OtherActor, UPrimitiveComponent* OtherComp,
    FVector NormalImpulse, const FHitResult& Hit)
{
    if (!HasAuthority()) return;

    const float ImpactSpeed = NormalImpulse.Size() / GetMass();
    if (ImpactSpeed < CollisionDamageThresholdSpeed) return;

    const float CollisionDamage = (ImpactSpeed - CollisionDamageThresholdSpeed)
                                  * 0.05f;

    FGameplayTagContainer Tags;
    Tags.AddTag(FBRGameplayTags::Get().Damage_Collision);
    ApplyDamage(CollisionDamage, OtherActor, Tags);

    // Also damage the character/vehicle we hit
    if (IBRDamageable* Target = Cast<IBRDamageable>(OtherActor))
    {
        Target->ApplyDamage(CollisionDamage * 0.5f, this, Tags);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRVehicleBase::OnRep_CurrentHealth()
{
    // Trigger VFX state changes (smoke at 50%, fire at 25%) — client only
    const float HealthPct = CurrentHealth / MaxHealthPoints;
    if (HealthPct < 0.25f)
    {
        // Activate fire Niagara component — set via Blueprint subclass
    }
}

void ABRVehicleBase::OnRep_bIsDestroyed()
{
    if (bIsDestroyed)
    {
        PlayDestructionEffects();
    }
}

void ABRVehicleBase::OnRep_Occupants()
{
    // UI can query occupant state after rep
}

// ─────────────────────────────────────────────────────────────────────────────
void ABRVehicleBase::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ABRVehicleBase, CurrentHealth);
    DOREPLIFETIME(ABRVehicleBase, bIsDestroyed);
    DOREPLIFETIME(ABRVehicleBase, Occupants);
}
