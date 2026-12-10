#include "FactoryLinkModule.h"
#include "Engine/AssetManager.h"
#include "Input/FGChildInputMappingContext.h"

DEFINE_LOG_CATEGORY(LogFactoryLink);

void FFactoryLinkModule::StartupModule()
{
	// The game finds the sections of Options > Controls > Keybinds as FGChildInputMappingContext primary assets, but only
	// scans its own Inputs folder. Add ours (Content/Input) so the "Factory Link" section shows up and can be rebound.
	UAssetManager::CallOrRegister_OnAssetManagerCreated(FSimpleMulticastDelegate::FDelegate::CreateLambda([]()
	{
		const int32 Found = UAssetManager::Get().ScanPathForPrimaryAssets(FPrimaryAssetType(TEXT("FGChildInputMappingContext")),
			TEXT("/FactoryLink/Input"), UFGChildInputMappingContext::StaticClass(), false);
		UE_LOG(LogFactoryLink, Log, TEXT("Key binding contexts found: %d"), Found);
	}));
}

IMPLEMENT_MODULE(FFactoryLinkModule, FactoryLink)
