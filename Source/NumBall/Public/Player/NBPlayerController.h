// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NBPlayerController.generated.h"

class UNBChatInput;
/**
 * 
 */
UCLASS()
class NUMBALL_API ANBPlayerController : public APlayerController
{
	GENERATED_BODY()
    
public:
	ANBPlayerController();
    
	virtual void BeginPlay() override;
    
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	void SetChatMessageString(const FString& InChatMessageString);
    
	void PrintChatMessageString(const FString& InChatMessageString);
    
	UFUNCTION(Client, Reliable)
	void ClientRPCPrintChatMessageString(const FString& InChatMessageString);
    
	UFUNCTION(Server, Reliable)
	void ServerRPCPrintChatMessageString(const FString& InChatMessageString);
    
protected:
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UNBChatInput> ChatInputWidgetClass;
    
	UPROPERTY()
	TObjectPtr<UNBChatInput> ChatInputWidgetInstance;
    
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> NotificationTextWidgetClass;
    
	UPROPERTY()
	TObjectPtr<UUserWidget> NotificationTextWidgetInstance;
    
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> TimerWidgetClass;
    
	UPROPERTY()
	TObjectPtr<UUserWidget> TimerWidgetInstance;
	
	FString ChatMessageString;
    
public:
	UPROPERTY(ReplicatedUsing = OnRep_NotificationText, BlueprintReadOnly)
	FText NotificationText;
	
	UFUNCTION()
	void OnRep_NotificationText();
	
	void UpdateNotificationWidget();
	
	void UpdateTimerWidget(int32 InRemainingTime);
	
	void SetChatInputActive(bool bIsActive);
};