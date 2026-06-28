#include "Movement/UBRCharacterMovementComponent.h"

#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"

// Custom compressed flag bits (bits 4-7 are free in vanilla CMC)
static constexpr uint8 FLAG_WantsProne   = 0x10;
static constexpr uint8 FLAG_WantsSlide   = 0x20;
static constexpr uint8 FLAG_Parachute    = 0x40;

// ─────────────────────────────────────────────────────────────────────────────
UBRCharacterMovementComponent::UBRCharacterMovementComponent()
{
    NavAgentProps.bCanCrouch = true;
    bCanWalkOffLedges = true;
    bCanWalkOffLedgesWhenCrouching = true;
}

void UBRCharacterMovementComponent::BeginPlay()
{
    Super::BeginPlay();

    if (const UCapsuleComponent* Capsule =
        CharacterOwner ? CharacterOwner->GetCapsuleComponent() : nullptr)
    {
        DefaultCapsuleHalfHeight = Capsule->GetUnscaledCapsuleHalfHeight();
    }
    DefaultMaxWalkSpeed = MaxWalkSpeed;
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRCharacterMovementComponent::TickComponent(float DeltaTime,
    ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // Slide timer decay — slide ends when timer expires or speed drops
    if (IsSliding())
    {
        SlideTimer += DeltaTime;
        if (SlideTimer >= SlideMaxDuration || Velocity.SizeSquared2D() < 100.f * 100.f)
        {
            SetMovementMode(MOVE_Walking);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
float UBRCharacterMovementComponent::GetMaxSpeed() const
{
    switch (MovementMode)
    {
        case MOVE_Custom:
        {
            const EBRCustomMovementMode CM =
                static_cast<EBRCustomMovementMode>(CustomMovementMode);
            switch (CM)
            {
                case EBRCustomMovementMode::CMOVE_Prone:     return ProneMaxSpeed;
                case EBRCustomMovementMode::CMOVE_Parachute: return ParachuteMaxHorizontalSpeed;
                default: break;
            }
            break;
        }
        default: break;
    }
    return Super::GetMaxSpeed();
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRCharacterMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
    Super::UpdateFromCompressedFlags(Flags);

    bWantsToProne = (Flags & FLAG_WantsProne) != 0;

    const bool bWantsSlide = (Flags & FLAG_WantsSlide) != 0;
    if (bWantsSlide && CanSlide())
    {
        SetMovementMode(MOVE_Custom,
            static_cast<uint8>(EBRCustomMovementMode::CMOVE_Slide));
        SlideTimer = 0.f;
    }

    const bool bWantsParachute = (Flags & FLAG_Parachute) != 0;
    if (bWantsParachute && !IsParachuting())
    {
        SetMovementMode(MOVE_Custom,
            static_cast<uint8>(EBRCustomMovementMode::CMOVE_Parachute));
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRCharacterMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
    const EBRCustomMovementMode CM =
        static_cast<EBRCustomMovementMode>(CustomMovementMode);

    switch (CM)
    {
        case EBRCustomMovementMode::CMOVE_Prone:
            PhysProne(DeltaTime);
            break;
        case EBRCustomMovementMode::CMOVE_Slide:
            PhysSlide(DeltaTime, Iterations);
            break;
        case EBRCustomMovementMode::CMOVE_Parachute:
            PhysParachute(DeltaTime);
            break;
        default:
            Super::PhysCustom(DeltaTime, Iterations);
            break;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void UBRCharacterMovementComponent::OnMovementModeChanged(
    EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
    Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);

    // Restore capsule height when leaving slide/prone
    if (PreviousMovementMode == MOVE_Custom)
    {
        const EBRCustomMovementMode PrevCM =
            static_cast<EBRCustomMovementMode>(PreviousCustomMode);

        if (PrevCM == EBRCustomMovementMode::CMOVE_Prone ||
            PrevCM == EBRCustomMovementMode::CMOVE_Slide)
        {
            if (CanStandUp())
            {
                if (UCapsuleComponent* Cap = CharacterOwner->GetCapsuleComponent())
                {
                    Cap->SetCapsuleHalfHeight(DefaultCapsuleHalfHeight);
                }
                MaxWalkSpeed = DefaultMaxWalkSpeed;
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// ── PRONE ────────────────────────────────────────────────────────────────────
void UBRCharacterMovementComponent::EnterProne()
{
    if (bProneActive) return;
    bWantsToProne = true;

    SetMovementMode(MOVE_Custom,
        static_cast<uint8>(EBRCustomMovementMode::CMOVE_Prone));

    if (UCapsuleComponent* Cap = CharacterOwner->GetCapsuleComponent())
    {
        Cap->SetCapsuleHalfHeight(ProneCapsuleHalfHeight);
    }
    MaxWalkSpeed = ProneMaxSpeed;
    bProneActive = true;
}

void UBRCharacterMovementComponent::ExitProne()
{
    if (!bProneActive || !CanStandUp()) return;

    bWantsToProne = false;
    bProneActive  = false;
    SetMovementMode(MOVE_Walking);
}

void UBRCharacterMovementComponent::PhysProne(float DeltaTime)
{
    // Treat prone as slow walking — reuse ground movement, capped by ProneMaxSpeed
    PhysWalking(DeltaTime, 0);
}

// ─────────────────────────────────────────────────────────────────────────────
// ── SLIDE ────────────────────────────────────────────────────────────────────
void UBRCharacterMovementComponent::TrySlide()
{
    if (!CanSlide()) return;

    SlideTimer = 0.f;
    SetMovementMode(MOVE_Custom,
        static_cast<uint8>(EBRCustomMovementMode::CMOVE_Slide));

    if (UCapsuleComponent* Cap = CharacterOwner->GetCapsuleComponent())
    {
        Cap->SetCapsuleHalfHeight(CrouchedHalfHeight);
    }
}

bool UBRCharacterMovementComponent::CanSlide() const
{
    return IsMovingOnGround()
        && Velocity.SizeSquared2D() >= (SlideMinEnterSpeed * SlideMinEnterSpeed)
        && !IsSliding()
        && !IsProne();
}

bool UBRCharacterMovementComponent::IsSliding() const
{
    return MovementMode == MOVE_Custom &&
           CustomMovementMode == static_cast<uint8>(EBRCustomMovementMode::CMOVE_Slide);
}

void UBRCharacterMovementComponent::PhysSlide(float DeltaTime, int32 Iterations)
{
    if (DeltaTime < MIN_TICK_TIME) return;

    // Apply friction: decelerate along current velocity direction
    const FVector FrictionAccel = -Velocity.GetSafeNormal() *
                                   SlideFriction * GetGravityZ() * -1.f;
    Velocity += FrictionAccel * DeltaTime;

    // Slope boost: add gravity component along slope
    FHitResult Hit;
    const FVector Delta = Velocity * DeltaTime;
    SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentRotation(),
                             true, Hit);

    if (Hit.IsValidBlockingHit())
    {
        HandleImpact(Hit, DeltaTime, Delta);
        SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit, true);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// ── PARACHUTE ────────────────────────────────────────────────────────────────
void UBRCharacterMovementComponent::DeployParachute()
{
    SetMovementMode(MOVE_Custom,
        static_cast<uint8>(EBRCustomMovementMode::CMOVE_Parachute));
    GravityScale = 0.f;   // we handle gravity manually in PhysParachute
}

void UBRCharacterMovementComponent::CutParachute()
{
    GravityScale = 1.f;
    SetMovementMode(MOVE_Falling);
}

bool UBRCharacterMovementComponent::IsParachuting() const
{
    return MovementMode == MOVE_Custom &&
           CustomMovementMode == static_cast<uint8>(EBRCustomMovementMode::CMOVE_Parachute);
}

void UBRCharacterMovementComponent::PhysParachute(float DeltaTime)
{
    // Horizontal: controlled by input, capped at ParachuteMaxHorizontalSpeed
    FVector HorizontalAccel = Acceleration;
    HorizontalAccel.Z = 0.f;

    Velocity += HorizontalAccel * DeltaTime;

    // Clamp horizontal speed
    FVector Horizontal = FVector(Velocity.X, Velocity.Y, 0.f);
    if (Horizontal.SizeSquared() >
        ParachuteMaxHorizontalSpeed * ParachuteMaxHorizontalSpeed)
    {
        Horizontal = Horizontal.GetSafeNormal() * ParachuteMaxHorizontalSpeed;
        Velocity.X = Horizontal.X;
        Velocity.Y = Horizontal.Y;
    }

    // Vertical: approach terminal velocity
    const float TargetVertical = ParachuteTerminalVelocity;
    Velocity.Z = FMath::FInterpTo(Velocity.Z, TargetVertical,
                                   DeltaTime, 2.0f);

    FHitResult Hit;
    SafeMoveUpdatedComponent(Velocity * DeltaTime,
                             UpdatedComponent->GetComponentRotation(),
                             true, Hit);

    if (Hit.IsValidBlockingHit())
    {
        // Landed — switch to walking
        GravityScale = 1.f;
        SetMovementMode(MOVE_Walking);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// ── VAULT ────────────────────────────────────────────────────────────────────
void UBRCharacterMovementComponent::BeginVault(const FVector& VaultTargetLocation)
{
    bVaultActive = true;
    VaultTarget  = VaultTargetLocation;
    SetMovementMode(MOVE_Custom,
        static_cast<uint8>(EBRCustomMovementMode::CMOVE_Vault));
}

void UBRCharacterMovementComponent::EndVault()
{
    bVaultActive = false;
    SetMovementMode(MOVE_Walking);
}

// ─────────────────────────────────────────────────────────────────────────────
// ── HELPERS ──────────────────────────────────────────────────────────────────
bool UBRCharacterMovementComponent::CanStandUp() const
{
    if (!CharacterOwner) return false;

    const UCapsuleComponent* Cap = CharacterOwner->GetCapsuleComponent();
    if (!Cap) return false;

    const FVector Location = UpdatedComponent->GetComponentLocation();
    const float TestRadius = Cap->GetScaledCapsuleRadius();
    const float TestHalfHeight = DefaultCapsuleHalfHeight;

    FCollisionQueryParams Params(SCENE_QUERY_STAT(BRCanStandUp), false, CharacterOwner);
    FHitResult Hit;

    return !GetWorld()->SweepSingleByChannel(
        Hit,
        Location,
        Location,
        FQuat::Identity,
        ECC_Pawn,
        FCollisionShape::MakeCapsule(TestRadius, TestHalfHeight),
        Params);
}

void UBRCharacterMovementComponent::SetCapsuleHalfHeightSmooth(
    float TargetHalfHeight, float DeltaTime)
{
    if (UCapsuleComponent* Cap = CharacterOwner->GetCapsuleComponent())
    {
        const float Current = Cap->GetUnscaledCapsuleHalfHeight();
        const float New = FMath::FInterpTo(Current, TargetHalfHeight, DeltaTime, 10.f);
        Cap->SetCapsuleHalfHeight(New);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
FNetworkPredictionData_Client*
UBRCharacterMovementComponent::GetPredictionData_Client() const
{
    if (!ClientPredictionData)
    {
        UBRCharacterMovementComponent* MutableThis =
            const_cast<UBRCharacterMovementComponent*>(this);
        MutableThis->ClientPredictionData =
            new FBRNetworkPredictionData_Client(*this);
    }
    return ClientPredictionData;
}

// ─────────────────────────────────────────────────────────────────────────────
// ── FSavedMove ───────────────────────────────────────────────────────────────
void FBRSavedMove::Clear()
{
    Super::Clear();
    bSavedWantsProne = 0;
    bSavedWantsSlide = 0;
    bSavedParachute  = 0;
}

uint8 FBRSavedMove::GetCompressedFlags() const
{
    uint8 Flags = Super::GetCompressedFlags();
    if (bSavedWantsProne) Flags |= FLAG_WantsProne;
    if (bSavedWantsSlide) Flags |= FLAG_WantsSlide;
    if (bSavedParachute)  Flags |= FLAG_Parachute;
    return Flags;
}

bool FBRSavedMove::CanCombineWith(const FSavedMovePtr& NewMove,
    ACharacter* InCharacter, float MaxDelta) const
{
    const FBRSavedMove* BRMove = static_cast<const FBRSavedMove*>(NewMove.Get());
    if (bSavedWantsProne != BRMove->bSavedWantsProne) return false;
    if (bSavedWantsSlide != BRMove->bSavedWantsSlide) return false;
    if (bSavedParachute  != BRMove->bSavedParachute)  return false;
    return Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
}

void FBRSavedMove::SetMoveFor(ACharacter* C, float InDeltaTime,
    FVector const& NewAccel,
    FNetworkPredictionData_Client_Character& ClientData)
{
    Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);

    if (const UBRCharacterMovementComponent* BRCMC =
        Cast<UBRCharacterMovementComponent>(C->GetCharacterMovement()))
    {
        bSavedWantsProne = BRCMC->IsProne()       ? 1 : 0;
        bSavedWantsSlide = BRCMC->IsSliding()     ? 1 : 0;
        bSavedParachute  = BRCMC->IsParachuting() ? 1 : 0;
    }
}

void FBRSavedMove::PrepMoveFor(ACharacter* C)
{
    Super::PrepMoveFor(C);
    if (UBRCharacterMovementComponent* BRCMC =
        Cast<UBRCharacterMovementComponent>(C->GetCharacterMovement()))
    {
        BRCMC->bWantsToProne = bSavedWantsProne != 0;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
FBRNetworkPredictionData_Client::FBRNetworkPredictionData_Client(
    const UCharacterMovementComponent& ClientMovement)
    : Super(ClientMovement)
{}

FSavedMovePtr FBRNetworkPredictionData_Client::AllocateNewMove()
{
    return MakeShared<FBRSavedMove>();
}
