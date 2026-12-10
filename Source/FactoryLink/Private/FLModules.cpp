#include "FLModules.h"
#include "FLClient.h"
#include "FLRemote.h"
#include "FLSubsystem.h"
#include "Command/CommandSender.h"
#include "FGPlayerController.h"

#define LOCTEXT_NAMESPACE "FactoryLink"

UFLGameInstanceModule::UFLGameInstanceModule()
{
	bRootModule = true;
	RemoteCallObjects.Add(UFLRemoteCallObject::StaticClass());
}

UFLGameWorldModule::UFLGameWorldModule()
{
	bRootModule = true;
	ModSubsystems.Add(AFLSubsystem::StaticClass());
	mChatCommands.Add(AFLChatCommand::StaticClass());
}

AFLChatCommand::AFLChatCommand()
{
	CommandName = TEXT("factorylink");
	Aliases.Add(TEXT("fl"));
	Usage = LOCTEXT("ChatUsage", "/factorylink (or /fl) - opens the Factory Link panel");
	bOnlyUsableByPlayer = true;
	MinNumberOfArguments = 0;
}

EExecutionStatus AFLChatCommand::ExecuteCommand_Implementation(UCommandSender* Sender, const TArray<FString>& Arguments, const FString& Label)
{
	AFGPlayerController* Controller = Sender ? Sender->GetPlayer() : nullptr;
	if (!Controller)
	{
		return EExecutionStatus::UNCOMPLETED;
	}
	// Commands run on the server: the panel opens on the sender's own screen.
	if (Controller->IsLocalController())
	{
		UFLClient::OpenPanelSoon(Controller->GetWorld());
	}
	else if (UFLRemoteCallObject* Remote = Controller->GetRemoteCallObjectOfClass<UFLRemoteCallObject>())
	{
		Remote->Client_OpenPanel();
	}
	return EExecutionStatus::COMPLETED;
}

#undef LOCTEXT_NAMESPACE
