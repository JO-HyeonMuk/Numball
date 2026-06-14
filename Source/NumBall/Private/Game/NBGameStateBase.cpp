// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/NBGameStateBase.h"

#include "Net/UnrealNetwork.h"
#include "NumBall/NumBall.h"
#include "Player/NBPlayerController.h"


ANBGameStateBase::ANBGameStateBase()
{
	RemainingTime = 15; 
	CurrentTurnPlayer = nullptr;
	
	MatchState = TEXT("Ready"); 
	WinnerName = TEXT("");
	
	NetUpdateFrequency = 100.0f;
}

void ANBGameStateBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ANBGameStateBase, RemainingTime);
	DOREPLIFETIME(ANBGameStateBase, CurrentTurnPlayer);
	
	DOREPLIFETIME(ANBGameStateBase, MatchState);
	DOREPLIFETIME(ANBGameStateBase, WinnerName);
}

void ANBGameStateBase::OnRep_RemainingTime()
{
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (ANBPlayerController* NBPC = Cast<ANBPlayerController>(PC))
		{
			NBPC->UpdateTimerWidget(RemainingTime);
		}
	}
}

void ANBGameStateBase::OnRep_CurrentTurnPlayer()
{
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (ANBPlayerController* NBPC = Cast<ANBPlayerController>(PC))
		{
			bool bIsMyTurn = (NBPC == CurrentTurnPlayer);
			
			NBPC->SetChatInputActive(bIsMyTurn);
		}
	}
}

void ANBGameStateBase::OnRep_MatchState()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!IsValid(PC)) return;
    
	ANBPlayerController* NBPC = Cast<ANBPlayerController>(PC);
	if (!IsValid(NBPC)) return;
	
	if (MatchState == TEXT("Ready"))
	{
		NBPC->SetChatInputActive(false);
		NBPC->NotificationText = FText::FromString(TEXT("다른 플레이어를 기다리는 중입니다..."));
		NBPC->UpdateNotificationWidget();
	}
	else if (MatchState == TEXT("Playing"))
	{
		NBPC->NotificationText = FText::FromString(TEXT("게임이 시작되었습니다! 숫자를 맞혀보세요."));
		NBPC->UpdateNotificationWidget();
		
		bool bIsMyTurn = (NBPC == CurrentTurnPlayer);
		NBPC->SetChatInputActive(bIsMyTurn);
	}

	else if (MatchState == TEXT("GameOver"))
	{
		NBPC->SetChatInputActive(false);
		
		FString FinalNotification = WinnerName.IsEmpty() ? 
			TEXT("제한 기회 소진! 무승부로 게임이 종료되었습니다.") : 
			FString::Printf(TEXT("게임 종료! 승리자: %s"), *WinnerName);
            
		NBPC->NotificationText = FText::FromString(FinalNotification);
		NBPC->UpdateNotificationWidget();
	}
}

void ANBGameStateBase::MulticastRPCBroadcastLoginMessage_Implementation(const FString& InNameString)
{
	FString NotificationString = InNameString + TEXT(" has joined the game.");
	
	NumBallFunctionLibray::MyPrintString(this, NotificationString, 3.0f, FColor::Green);
	
}
