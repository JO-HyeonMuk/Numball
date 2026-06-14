// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NBGameModeBase.generated.h"

class ANBPlayerController;
/**
 * 
 */
UCLASS()
class NUMBALL_API ANBGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	virtual void OnPostLogin(AController* NewPlayer) override;
	
	FString GenerateSecretNumber();
	
	bool IsGuessNumberString(const FString& InNumberString);
	
	FString JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString);
	
	virtual void BeginPlay() override;
	
	void PrintChatMessageString(ANBPlayerController* InChattingPlayerController, const FString& InChatMessageString);
	
	void IncreseGuessCount(ANBPlayerController* InChattingPlayerController);

	void ResetGame();

	void JudgeGame(ANBPlayerController* InChattingPlayerController,int InStrikeCount);
protected:
	FString SecretNumberString;
	
	FTimerHandle TurnTimerHandle;
	
	int32 TurnDuration = 15; 
	int32 CurrentTurnIndex = 0;
	
	TArray<TObjectPtr<ANBPlayerController>> AllPlayerControllers;
	
	void UpdateTurnTimer();
	
	void AdvanceTurn();

	void HandleTurnTimeout();

};