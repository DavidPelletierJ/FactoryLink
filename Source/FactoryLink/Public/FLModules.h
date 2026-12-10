#pragma once

#include "CoreMinimal.h"
#include "Command/ChatCommandInstance.h"
#include "Module/GameInstanceModule.h"
#include "Module/GameWorldModule.h"
#include "FLModules.generated.h"

/** Root game instance module: registers the remote call object. Found by SML because bRootModule is set. */
UCLASS()
class FACTORYLINK_API UFLGameInstanceModule : public UGameInstanceModule
{
	GENERATED_BODY()
public:
	UFLGameInstanceModule();
};

/** Root game world module: spawns the names subsystem and registers the chat command. */
UCLASS()
class FACTORYLINK_API UFLGameWorldModule : public UGameWorldModule
{
	GENERATED_BODY()
public:
	UFLGameWorldModule();
};

/** "/factorylink" (or "/fl") opens the panel. */
UCLASS()
class FACTORYLINK_API AFLChatCommand : public AChatCommandInstance
{
	GENERATED_BODY()
public:
	AFLChatCommand();
	virtual EExecutionStatus ExecuteCommand_Implementation(UCommandSender* Sender, const TArray<FString>& Arguments, const FString& Label) override;
};
