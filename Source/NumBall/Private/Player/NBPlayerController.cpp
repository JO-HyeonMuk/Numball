// Fill out your copyright notice in the Description page of Project Settings.

#include "Player/NBPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Components/EditableTextBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Game/NBGameModeBase.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/OutputDeviceNull.h"
#include "Net/UnrealNetwork.h"
#include "NumBall/NumBall.h"
#include "Player/NBPlayerState.h"
#include "UI/NBChatInput.h"

ANBPlayerController::ANBPlayerController()
{
    bReplicates = true;
}

void ANBPlayerController::BeginPlay()
{
    Super::BeginPlay();
    
    if (IsLocalController() == false) return;

    if (IsValid(NotificationTextWidgetClass) == true)
    {
       NotificationTextWidgetInstance = CreateWidget<UUserWidget>(this, NotificationTextWidgetClass);
       if (IsValid(NotificationTextWidgetInstance) == true)
       {
          NotificationTextWidgetInstance->AddToViewport();
          UpdateNotificationWidget();
       }
    }
       
    FInputModeUIOnly InputModeUIOnly;
    SetInputMode(InputModeUIOnly);

    if (IsValid(ChatInputWidgetClass) == true)
    {
       ChatInputWidgetInstance = CreateWidget<UNBChatInput>(this, ChatInputWidgetClass);
       if (IsValid(ChatInputWidgetInstance) == true)
       {
          ChatInputWidgetInstance->AddToViewport();
       }
    }
	
	if (IsValid(TimerWidgetClass))
	{
		TimerWidgetInstance = CreateWidget<UUserWidget>(this, TimerWidgetClass);
		if (IsValid(TimerWidgetInstance))
		{
			TimerWidgetInstance->AddToViewport();
		}
	}
}

void ANBPlayerController::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ThisClass, NotificationText);
}

void ANBPlayerController::SetChatMessageString(const FString& InChatMessageString)
{
    ChatMessageString = InChatMessageString;
    
    if (IsLocalController() == true)
    {
       ANBPlayerState* NBPS = GetPlayerState<ANBPlayerState>();
       if (IsValid(NBPS) == true)
       {
          FString CombinedMessageString = NBPS->PlayerNameString + TEXT(": ") + InChatMessageString;
       
          ServerRPCPrintChatMessageString(CombinedMessageString);
       }
    }
}

void ANBPlayerController::PrintChatMessageString(const FString& InChatMessageString)
{
     NumBallFunctionLibray::MyPrintString(this, InChatMessageString, 1.0f);
}

void ANBPlayerController::ClientRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
    if (IsLocalController() == true)
    {
        PrintChatMessageString(InChatMessageString);
    }
}

void ANBPlayerController::ServerRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
    AGameModeBase* GM = UGameplayStatics::GetGameMode(this);
    if (IsValid(GM) == true)
    {
       ANBGameModeBase* NBGM = Cast<ANBGameModeBase>(GM);
       if (IsValid(NBGM) == true)
       {
          NBGM->PrintChatMessageString(this, InChatMessageString);
       }
    }
}

void ANBPlayerController::OnRep_NotificationText()
{
    UpdateNotificationWidget();
}

void ANBPlayerController::UpdateNotificationWidget()
{
    if (IsValid(NotificationTextWidgetInstance) == false) return;

    FString Command = FString::Printf(TEXT("SetNotificationText \"%s\""), *NotificationText.ToString());
    FOutputDeviceNull ar;
    NotificationTextWidgetInstance->CallFunctionByNameWithArguments(*Command, ar, NULL, true);
}

void ANBPlayerController::UpdateTimerWidget(int32 InRemainingTime)
{
	if (IsValid(TimerWidgetInstance) == false) return;
	
	FString Command = FString::Printf(TEXT("SetTimerText %d"), InRemainingTime);
	FOutputDeviceNull ar;
	TimerWidgetInstance->CallFunctionByNameWithArguments(*Command, ar, NULL, true);
}

void ANBPlayerController::SetChatInputActive(bool bIsActive)
{
	if (IsValid(ChatInputWidgetInstance) == false) return;

	if (IsValid(ChatInputWidgetInstance->EditableTextBox_ChatInput))
	{
		ChatInputWidgetInstance->EditableTextBox_ChatInput->SetIsReadOnly(!bIsActive);
        
		if (bIsActive)
		{
			ChatInputWidgetInstance->EditableTextBox_ChatInput->SetHintText(FText::FromString(TEXT("당신의 턴입니다! 3자리 숫자를 입력하세요.")));
			
			ChatInputWidgetInstance->EditableTextBox_ChatInput->SetUserFocus(this);
		}
		else
		{
			ChatInputWidgetInstance->EditableTextBox_ChatInput->SetHintText(FText::FromString(TEXT("상대방의 턴을 기다리는 중...")));
			
			if (FSlateApplication::IsInitialized())
			{
				FSlateApplication::Get().ClearUserFocus(0);
			}
		}
	}
}
