// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "NBGameStateBase.generated.h"

class ANBPlayerController;
/**
 * 
 */
UCLASS()
class NUMBALL_API ANBGameStateBase : public AGameStateBase
{
	GENERATED_BODY()
public:
	ANBGameStateBase();
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCBroadcastLoginMessage(const FString& InNameString = FString(TEXT("XXXXXXX")));

public:

	UPROPERTY(ReplicatedUsing = OnRep_RemainingTime, BlueprintReadOnly, Category = "TurnSystem")
	int32 RemainingTime;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentTurnPlayer, BlueprintReadOnly, Category = "TurnSystem")
	TObjectPtr<ANBPlayerController> CurrentTurnPlayer;
	
	UPROPERTY(ReplicatedUsing = OnRep_MatchState, BlueprintReadOnly, Category = "GameFlow")
	FString MatchState;
	
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "GameFlow")
	FString WinnerName;

	UFUNCTION()
	void OnRep_RemainingTime();

	UFUNCTION()
	void OnRep_CurrentTurnPlayer();
	
	UFUNCTION()
	void OnRep_MatchState();
	
protected:
	
	

};