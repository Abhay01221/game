#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "ABRPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKillCountChanged, int32, NewCount);

/**
 * ABRPlayerState
 * Replicated per-player stats: kill count, finish rank, alive flag.
 */
UCLASS()
class BRGAMEPLAY_API ABRPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void AddKill();
    void SetFinishRank(int32 Rank);

    UFUNCTION(BlueprintPure, Category="BR|PlayerState")
    int32 GetKillCount() const { return KillCount; }

    UFUNCTION(BlueprintPure, Category="BR|PlayerState")
    int32 GetFinishRank() const { return FinishRank; }

    UPROPERTY(BlueprintAssignable, Category="BR|PlayerState")
    FOnKillCountChanged OnKillCountChanged;

private:
    UPROPERTY(ReplicatedUsing=OnRep_KillCount)
    int32 KillCount = 0;

    UPROPERTY(Replicated)
    int32 FinishRank = 0;

    UFUNCTION()
    void OnRep_KillCount();
};
