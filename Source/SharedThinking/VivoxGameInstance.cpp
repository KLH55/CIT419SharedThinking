#include "VivoxGameInstance.h"

void UVivoxGameInstance::Init()
{
	Super::Init();
}

void UVivoxGameInstance::InitializeVivox()
{
	UE_LOG(LogTemp, Warning, TEXT("InitializeVivox called! GameInstance: %s"),
		*GetName());
	
	//Prevent from initializing more than once
	if (VivoxVoiceClient)
	{
		UE_LOG(LogTemp, Warning, TEXT("Vivox is already initialized for this Game Instance."));
		return;
	}

	//Load and get reference to client
	FVivoxCoreModule* VivoxModule =
		&FModuleManager::Get().LoadModuleChecked<FVivoxCoreModule>(TEXT("VivoxCore"));

	VivoxVoiceClient = &VivoxModule->VoiceClient();

	VivoxCoreError Status = VivoxVoiceClient->Initialize();

	if (Status == VxErrorSuccess)
	{
		UE_LOG(LogTemp, Log, TEXT("Vivox initialized successfully!"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Vivox initialization failed: %s"),
			ANSI_TO_TCHAR(FVivoxCoreModule::ErrorToString(Status)));
	}
}

// Shuts down vivox
void UVivoxGameInstance::Shutdown()
{
	if (VivoxVoiceClient)
	{
		VivoxVoiceClient->Uninitialize();
	}

	Super::Shutdown();
}

void UVivoxGameInstance::LoginToVivox(const FString& PlayerName)
{
	UE_LOG(LogTemp, Warning, TEXT("LoginToVivox called! Player: %s"), *PlayerName);
	if (!VivoxVoiceClient) return;

	// Creates player account.
	LoggedInAccountId = AccountId(VivoxIssuer, PlayerName, VivoxDomain);
	VivoxLoginSession = &VivoxVoiceClient->GetLoginSession(LoggedInAccountId);

	FTimespan TokenExpiration = FTimespan::FromSeconds(90);
	FString LoginToken = VivoxLoginSession->GetLoginToken(VivoxSecretKey, TokenExpiration);

	// Joins main voice lobby
	ILoginSession::FOnBeginLoginCompletedDelegate OnLoginComplete;
	OnLoginComplete.BindLambda([this](VivoxCoreError Error)
	{
		if (Error == VxErrorSuccess)
		{
			UE_LOG(LogTemp, Log, TEXT("Vivox Login Succeeded!"));
			
			JoinVoiceChannel(TEXT("MainLobby"), false);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Vivox Login Failed: %s"), ANSI_TO_TCHAR(FVivoxCoreModule::ErrorToString(Error)));
		}
	});

	VivoxLoginSession->BeginLogin(VivoxServer, LoginToken, OnLoginComplete);
}

void UVivoxGameInstance::JoinVoiceChannel(const FString& ChannelName, bool bIsEchoChannel)
{
	// Checks if player is logged in before joining.
	if (!VivoxLoginSession || VivoxLoginSession->State() != LoginState::LoggedIn)
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot join channel: Not logged into Vivox."));
		return;
	}

	ChannelType Type = bIsEchoChannel ? ChannelType::Echo : ChannelType::NonPositional;
	ChannelId TargetChannel = ChannelId(VivoxIssuer, ChannelName, VivoxDomain, Type);

	IChannelSession& ChannelSession = VivoxLoginSession->GetChannelSession(TargetChannel);

	FTimespan TokenExpiration = FTimespan::FromSeconds(90);
	FString JoinToken = ChannelSession.GetConnectToken(VivoxSecretKey, TokenExpiration);

	IChannelSession::FOnBeginConnectCompletedDelegate OnConnectComplete;
	OnConnectComplete.BindLambda([ChannelName](VivoxCoreError Error)
	{
		if (Error == VxErrorSuccess)
		{
			UE_LOG(LogTemp, Log, TEXT("Successfully joined voice channel: %s"), *ChannelName);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to join voice channel: %s"), ANSI_TO_TCHAR(FVivoxCoreModule::ErrorToString(Error)));
		}
	});

	VivoxCoreError ConnectStatus = ChannelSession.BeginConnect(true, false, true, JoinToken, OnConnectComplete);
	if (ConnectStatus != VxErrorSuccess)
	{
		UE_LOG(LogTemp, Error, TEXT("BeginConnect failed immediately: %s"),
			ANSI_TO_TCHAR(FVivoxCoreModule::ErrorToString(ConnectStatus)));
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("Vivox channel connection request submitted."));
	}
}
