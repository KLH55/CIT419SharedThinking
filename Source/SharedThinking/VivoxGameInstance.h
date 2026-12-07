#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "VivoxCore.h"
#include "VivoxGameInstance.generated.h"

// Custom game instance to manage Vivox SDK, login, and voice channel conncetions.

UCLASS()
class UVivoxGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	UFUNCTION(BlueprintCallable)
	void LoginToVivox(const FString& PlayerName);

	UFUNCTION(BlueprintCallable)
	void InitializeVivox();

	UFUNCTION(BlueprintCallable)
	void JoinVoiceChannel(const FString& ChannelName, bool bIsEchoChannel = false);

private:
	// credentials
	const FString VivoxServer = TEXT("https://unity.vivox.com/appconfig/24755-ass4-93464");
	const FString VivoxDomain = TEXT("mtu1xp.vivox.com");
	const FString VivoxIssuer = TEXT("24755-ass4-93464");
	const FString VivoxSecretKey = TEXT("u8jFCd3ENlTJ6zcuXELFl8Uw1z9Ln6gq");

	IClient* VivoxVoiceClient = nullptr;
	AccountId LoggedInAccountId;
	ILoginSession* VivoxLoginSession = nullptr;
};
