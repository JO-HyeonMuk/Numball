// Fill out your copyright notice in the Description page of Project Settings.

#include "Game/NBGameModeBase.h"

#include "EngineUtils.h"
#include "Game/NBGameStateBase.h"
#include "Player/NBPlayerController.h"
#include "Player/NBPlayerState.h"


void ANBGameModeBase::OnPostLogin(AController* NewPlayer)
{
    Super::OnPostLogin(NewPlayer);
    
    ANBPlayerController* NBPlayerController = Cast<ANBPlayerController>(NewPlayer);
    if (IsValid(NBPlayerController))
    {
       // 신규 컨트롤러를 서버 배열에 안전하게 등록
       AllPlayerControllers.Add(NBPlayerController);
       
       // 플레이어 이름 자동 부여 (Player 1, Player 2...)
       ANBPlayerState* NBPS = NBPlayerController->GetPlayerState<ANBPlayerState>();
       if (IsValid(NBPS))
       {
          NBPS->PlayerNameString = TEXT("Player ") + FString::FromInt(AllPlayerControllers.Num());
       }
       
       ANBGameStateBase* NBGS = GetGameState<ANBGameStateBase>();
       if (IsValid(NBGS))
       {
          NBGS->MulticastRPCBroadcastLoginMessage(NBPS->PlayerNameString);
       	
          if (NBGS->MatchState == TEXT("Ready"))
          {
              if (AllPlayerControllers.Num() >= 2)
              {
                  NBGS->MatchState = TEXT("Playing");
                  NBGS->WinnerName = TEXT("");
                  
                  CurrentTurnIndex = 0;
                  NBGS->CurrentTurnPlayer = AllPlayerControllers[CurrentTurnIndex];
                  NBGS->RemainingTime = TurnDuration;
         
                  GetWorldTimerManager().SetTimer(TurnTimerHandle, this, &ANBGameModeBase::UpdateTurnTimer, 1.0f, true);
              	
                  NBGS->OnRep_MatchState(); 
              }
              else
              {
                  NBGS->MatchState = TEXT("Ready");
                  NBGS->OnRep_MatchState();
              }
          }
       }
    }
}

FString ANBGameModeBase::GenerateSecretNumber()
{
	TArray<int32> Numbers;
	for (int32 i = 1; i <= 9; ++i)
	{
		Numbers.Add(i);
	}
    
	FMath::RandInit(FDateTime::Now().GetTicks());
    
	FString Result;
	for (int32 i = 0; i < 3; ++i)
	{
		int32 Index = FMath::RandRange(0, Numbers.Num() - 1);
		Result.Append(FString::FromInt(Numbers[Index]));
		Numbers.RemoveAt(Index);
	}
	
	UE_LOG(LogTemp, Warning, TEXT("[SERVER] Generated Secret Number: %s"), *Result);
    
	return Result;
}

bool ANBGameModeBase::IsGuessNumberString(const FString& InNumberString)
{
	bool bCanPlay = false;
    
	do
	{
		if (InNumberString.Len() != 3)
		{
			break;
		}
       
		bool bIsUnique = true;
		TSet<TCHAR> UniqueDigits;
		for (TCHAR C : InNumberString)
		{
			if (FChar::IsDigit(C) == false || C == '0')
			{
				bIsUnique = false;
				break;
			}
          
			UniqueDigits.Add(C);
		}
		if (bIsUnique == false || UniqueDigits.Num() != 3)
		{
			break;
		}
		bCanPlay = true;
	} while (false);
    
	return bCanPlay;
}

FString ANBGameModeBase::JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString)
{
	int32 StrikeCount = 0, BallCount = 0;
    
	for (int32 i = 0; i < 3; ++i)
	{
		if (InSecretNumberString[i] == InGuessNumberString[i])
		{
			StrikeCount++;
		}
		else
		{
			FString PlayerGuessChar = FString::Printf(TEXT("%c"), InGuessNumberString[i]);
			if (InSecretNumberString.Contains(PlayerGuessChar))
			{
				BallCount++;
			}
		}
	}
	if (StrikeCount == 0 && BallCount == 0)
	{
		return TEXT("OUT");
	}
	return FString::Printf(TEXT("%dS-%dB"), StrikeCount, BallCount);
}

void ANBGameModeBase::BeginPlay()
{
	Super::BeginPlay();
	SecretNumberString = GenerateSecretNumber();
	
	if (AllPlayerControllers.Num() > 0)
	{
		if (ANBGameStateBase* NBGS = GetGameState<ANBGameStateBase>())
		{
			CurrentTurnIndex = 0;
			NBGS->CurrentTurnPlayer = AllPlayerControllers[CurrentTurnIndex];
			NBGS->RemainingTime = TurnDuration;
			
			GetWorldTimerManager().SetTimer(TurnTimerHandle, this, &ANBGameModeBase::UpdateTurnTimer, 1.0f, true);
		}
	}
}

void ANBGameModeBase::PrintChatMessageString(ANBPlayerController* InChattingPlayerController, const FString& InChatMessageString)
{
    if (!IsValid(InChattingPlayerController)) return;
	
    ANBGameStateBase* NBGS = GetGameState<ANBGameStateBase>();
    if (IsValid(NBGS) && NBGS->CurrentTurnPlayer != InChattingPlayerController)
    {
        return;
    }

    int Index = InChatMessageString.Len() - 3;
    FString GuessNumberString = InChatMessageString.RightChop(Index);
    
    if (IsGuessNumberString(GuessNumberString))
    {
       FString JudgeResultString = JudgeResult(SecretNumberString, GuessNumberString);
       IncreseGuessCount(InChattingPlayerController);
       
       ANBPlayerState* NBPS = InChattingPlayerController->GetPlayerState<ANBPlayerState>();
       FString AttempInfo = TEXT("");
       if (IsValid(NBPS))
       {
          AttempInfo = FString::Printf(TEXT(" [%d/%d]"), NBPS->CurrentGuessCount, NBPS->MaxGuessCount);
       }
       
       FString CombinedMessageString = InChatMessageString + TEXT(" -> ") + JudgeResultString + AttempInfo;
       for (TActorIterator<ANBPlayerController> It(GetWorld()); It; ++It)
       {
          if (IsValid(*It)) (*It)->ClientRPCPrintChatMessageString(CombinedMessageString);
       }
       
       int32 StrikeCount = 0;
       if (JudgeResultString.Left(1).IsNumeric())
       {
          StrikeCount = FCString::Atoi(*JudgeResultString.Left(1));
       }
    	
       JudgeGame(InChattingPlayerController, StrikeCount);
 
       if (IsValid(NBGS) && NBGS->MatchState == TEXT("Playing"))
       {
           AdvanceTurn();
       }
    }
    else
    {
       for (TActorIterator<ANBPlayerController> It(GetWorld()); It; ++It)
       {
          if (IsValid(*It)) (*It)->ClientRPCPrintChatMessageString(InChatMessageString);
       }
    }
}
void ANBGameModeBase::IncreseGuessCount(ANBPlayerController* InChattingPlayerController)
{
	ANBPlayerState* NBPS = InChattingPlayerController->GetPlayerState<ANBPlayerState>();
	if (IsValid(NBPS))
	{
		NBPS->CurrentGuessCount++;
	}
}

void ANBGameModeBase::ResetGame()
{
	SecretNumberString = GenerateSecretNumber();
    
	ANBGameStateBase* NBGS = GetGameState<ANBGameStateBase>();
	if (!IsValid(NBGS)) return;

	for (const auto& NBPlayerController : AllPlayerControllers)
	{
		if (IsValid(NBPlayerController))
		{
			ANBPlayerState* NBPS = NBPlayerController->GetPlayerState<ANBPlayerState>();
			if (IsValid(NBPS))
			{
				NBPS->CurrentGuessCount = 0;
			}
		}
	}

	NBGS->MatchState = TEXT("Playing");
	NBGS->WinnerName = TEXT("");

	CurrentTurnIndex = 0;
	NBGS->CurrentTurnPlayer = AllPlayerControllers[CurrentTurnIndex];
	NBGS->RemainingTime = TurnDuration;

	GetWorldTimerManager().SetTimer(TurnTimerHandle, this, &ANBGameModeBase::UpdateTurnTimer, 1.0f, true);
 
	NBGS->OnRep_MatchState();
}

void ANBGameModeBase::JudgeGame(ANBPlayerController* InChattingPlayerController, int InStrikeCount)
{
	ANBGameStateBase* NBGS = GetGameState<ANBGameStateBase>();
	if (!IsValid(NBGS)) return;

	bool bGameEnded = false;

	if (3 == InStrikeCount)
	{
		ANBPlayerState* WinnerPS = InChattingPlayerController->GetPlayerState<ANBPlayerState>();
		if (IsValid(WinnerPS))
		{
			NBGS->MatchState = TEXT("GameOver");
			NBGS->WinnerName = WinnerPS->PlayerNameString;
			bGameEnded = true;
		}
	}
	else
	{
		bool bIsDraw = true;
		for (const auto& PC : AllPlayerControllers)
		{
			if (IsValid(PC))
			{
				ANBPlayerState* NBPS = PC->GetPlayerState<ANBPlayerState>();
				if (IsValid(NBPS) && NBPS->CurrentGuessCount < NBPS->MaxGuessCount)
				{
					bIsDraw = false;
					break;
				}
			}
		}
   
		if (bIsDraw)
		{
			NBGS->MatchState = TEXT("GameOver");
			NBGS->WinnerName = TEXT(""); 
			bGameEnded = true;
		}
	}
	if (bGameEnded)
	{
		GetWorldTimerManager().ClearTimer(TurnTimerHandle);

		NBGS->OnRep_MatchState();
		FTimerHandle ResetDelayHandle;
		GetWorldTimerManager().SetTimer(ResetDelayHandle, this, &ANBGameModeBase::ResetGame, 5.0f, false);
	}
}

void ANBGameModeBase::UpdateTurnTimer()
{
	ANBGameStateBase* NBGS = GetGameState<ANBGameStateBase>();
	if (!IsValid(NBGS)) return;

	NBGS->RemainingTime--;
	
	if (APlayerController* ServerPC = GetWorld()->GetFirstPlayerController())
	{
		if (ANBPlayerController* NBServerPC = Cast<ANBPlayerController>(ServerPC))
		{
			NBServerPC->UpdateTimerWidget(NBGS->RemainingTime);
		}
	}
	
	if (NBGS->RemainingTime <= 0)
	{
		HandleTurnTimeout();
	}
}

void ANBGameModeBase::AdvanceTurn()
{
	ANBGameStateBase* NBGS = GetGameState<ANBGameStateBase>();
	if (!IsValid(NBGS) || AllPlayerControllers.Num() == 0) return;
	
	CurrentTurnIndex = (CurrentTurnIndex + 1) % AllPlayerControllers.Num();
	
	NBGS->CurrentTurnPlayer = AllPlayerControllers[CurrentTurnIndex];
	NBGS->RemainingTime = TurnDuration; 
	
	NBGS->OnRep_CurrentTurnPlayer();
}

void ANBGameModeBase::HandleTurnTimeout()
{
	ANBGameStateBase* NBGS = GetGameState<ANBGameStateBase>();
	if (!IsValid(NBGS)) return;
	
	if (IsValid(NBGS->CurrentTurnPlayer))
	{
		IncreseGuessCount(NBGS->CurrentTurnPlayer);

		FString TimeoutMsg = TEXT("[SYSTEM] 시간 초과! 기회가 1회 소진되며 차례가 넘어갑니다.");
		for (auto PC : AllPlayerControllers)
		{
			if (IsValid(PC)) PC->ClientRPCPrintChatMessageString(TimeoutMsg);
		}
		
		JudgeGame(NBGS->CurrentTurnPlayer, 0);
	}
	
	AdvanceTurn();
}
