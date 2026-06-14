// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/NBChatInput.h"

#include "Components/EditableTextBox.h"
#include "Player/NBPlayerController.h"



void UNBChatInput::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (IsValid(EditableTextBox_ChatInput) == false)
	{
		UE_LOG(LogTemp, Error, TEXT("[CRITICAL] EditableTextBox_ChatInput은 nullptr입니다! WBP_ChatInput의 컴포넌트 이름을 확인하세요."));
		return;
	}

	if (EditableTextBox_ChatInput->OnTextCommitted.IsAlreadyBound(this, &ThisClass::OnChatInputTextCommitted) == false)
	{
		EditableTextBox_ChatInput->OnTextCommitted.AddDynamic(this, &ThisClass::OnChatInputTextCommitted);    
	}  
}

void UNBChatInput::NativeDestruct()
{
	if (IsValid(EditableTextBox_ChatInput) == true)
	{
		if (EditableTextBox_ChatInput->OnTextCommitted.IsAlreadyBound(this, &ThisClass::OnChatInputTextCommitted) == true)
		{
			EditableTextBox_ChatInput->OnTextCommitted.RemoveDynamic(this, &ThisClass::OnChatInputTextCommitted);
		}
	}

	Super::NativeDestruct();
}
void UNBChatInput::OnChatInputTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		APlayerController* OwningPlayerController = GetOwningPlayer();
		if (IsValid(OwningPlayerController) == true)
		{
			ANBPlayerController* OwningNBPlayerController = Cast<ANBPlayerController>(OwningPlayerController);
			if (IsValid(OwningNBPlayerController) == true)
			{
				OwningNBPlayerController->SetChatMessageString(Text.ToString());

				EditableTextBox_ChatInput->SetText(FText());
			}
		}
	}
}