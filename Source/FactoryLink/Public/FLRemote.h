#pragma once

#include "CoreMinimal.h"
#include "FGRemoteCallObject.h"
#include "FLRemote.generated.h"

class AFGBuildable;
class AFGCharacterPlayer;
class APlayerController;

/** What a player can do to a building from the panel. Works the same for the host, a client and single player. */
class FACTORYLINK_API FFLActions
{
public:
	/** Opens the building's own window, as if the player had walked up to it and pressed the use key. Local. */
	static bool OpenWindow(APlayerController* Controller, AFGBuildable* Building);

	/** Moves the player next to the building (the server does it). */
	static void Teleport(APlayerController* Controller, AFGBuildable* Building);

	/** Pauses or resumes production (the server does it). */
	static void SetPaused(APlayerController* Controller, const TArray<AFGBuildable*>& Buildings, bool bPaused);

	/** Names a building (the server does it). An empty name goes back to the default one. */
	static void Rename(APlayerController* Controller, AFGBuildable* Building, const FString& Name);

	// Server side
	static bool ServerTeleport(AFGCharacterPlayer* Character, AFGBuildable* Building);
	static void ServerSetPaused(const TArray<AFGBuildable*>& Buildings, bool bPaused);
	static void ServerRename(AFGBuildable* Building, const FString& Name);
};

/** Carries the panel's actions from a client to the server, and the chat command back. */
UCLASS()
class FACTORYLINK_API UFLRemoteCallObject : public UFGRemoteCallObject
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(Server, Reliable)
	void Server_Teleport(AFGBuildable* Building);

	UFUNCTION(Server, Reliable)
	void Server_SetPaused(const TArray<AFGBuildable*>& Buildings, bool bPaused);

	UFUNCTION(Server, Reliable)
	void Server_Rename(AFGBuildable* Building, const FString& Name);

	/** The chat command runs on the server: this opens the panel on the player's own screen. */
	UFUNCTION(Client, Reliable)
	void Client_OpenPanel();

	/** An RCO needs a replicated property to be sent to its player. */
	UPROPERTY(Replicated)
	bool mForceNetField_UFLRemoteCallObject = false;
};
