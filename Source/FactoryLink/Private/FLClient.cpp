#include "FLClient.h"
#include "FactoryLinkModule.h"
#include "FLCatalog.h"
#include "FLPanel.h"
#include "FLRemote.h"
#include "FGCharacterPlayer.h"
#include "FGInputLibrary.h"
#include "InputAction.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	const TCHAR* OpenActionPath = TEXT("/FactoryLink/Input/IA_FL_OpenPanel.IA_FL_OpenPanel");
	const TCHAR* OpenMappingName = TEXT("FL_OpenPanel");
	const TCHAR* ConfigSection = TEXT("FactoryLink");

	/** How long to wait for a building window to show up after asking for it. */
	constexpr double WindowAppearTimeout = 3.0;
}

bool UFLClient::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

bool UFLClient::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UFLClient::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UFLClient, STATGROUP_Tickables);
}

UFLClient* UFLClient::Get(const UWorld* World)
{
	return World ? World->GetSubsystem<UFLClient>() : nullptr;
}

void UFLClient::OpenPanelSoon(UWorld* World)
{
	if (UFLClient* Client = Get(World))
	{
		Client->OpenSoonTime = World->GetRealTimeSeconds() + 0.15;
	}
}

APlayerController* UFLClient::GetLocalController() const
{
	APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	return Controller && Controller->IsLocalController() ? Controller : nullptr;
}

bool UFLClient::IsPanelOpen() const
{
	return Panel && Panel->IsOpen();
}

void UFLClient::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	APlayerController* Controller = GetLocalController();
	if (!Controller)
	{
		return;
	}
	const double Now = GetWorld()->GetRealTimeSeconds();

	if (OpenSoonTime >= 0.0 && Now >= OpenSoonTime)
	{
		OpenSoonTime = -1.0;
		OpenPanel();
	}

	// Back to the panel once the building window opened from it is closed. A game window shows the mouse cursor.
	if (bWatchingWindow)
	{
		const AFGCharacterPlayer* Character = Cast<AFGCharacterPlayer>(Controller->GetPawn());
		const bool bWindowOpen = Controller->bShowMouseCursor || (Character && Character->IsInteractWidgetOpen());
		if (bWindowOpen)
		{
			bWindowSeen = true;
		}
		else if (bWindowSeen)
		{
			bWatchingWindow = false;
			if (GetReturnToPanel())
			{
				OpenPanel();
			}
		}
		else if (Now - WatchStartTime > WindowAppearTimeout)
		{
			bWatchingWindow = false;
		}
	}

	// The panel key. While the panel is open it has the keyboard and closes itself; while another menu shows the mouse
	// cursor (inventory, pause menu, a machine...) the key does nothing.
	RefreshBoundKey(Controller);
	const bool bKeyDown = BoundKey.IsValid() && Controller->IsInputKeyDown(BoundKey);
	if (bKeyDown && !bKeyWasDown && !IsPanelOpen() && !Controller->bShowMouseCursor)
	{
		OpenPanel();
	}
	bKeyWasDown = bKeyDown;
}

void UFLClient::RefreshBoundKey(APlayerController* Controller)
{
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (KeyCheckedTime >= 0.0 && Now >= KeyCheckedTime && Now - KeyCheckedTime < 1.0)
	{
		return;
	}
	KeyCheckedTime = Now;

	if (!OpenAction.IsValid())
	{
		OpenAction = LoadObject<UInputAction>(nullptr, OpenActionPath);
	}
	FKey Key = EKeys::J;
	if (const UInputAction* Action = OpenAction.Get())
	{
		FKey Mapped;
		if (UFGInputLibrary::GetCurrentMappingForInputAction(Controller, Action, Mapped, TArray<FKey>(), FName(OpenMappingName), nullptr))
		{
			// An invalid key here means the player cleared the binding.
			Key = Mapped;
		}
	}
	if (Key != BoundKey)
	{
		BoundKey = Key;
		UE_LOG(LogFactoryLink, Log, TEXT("Panel key: %s"), BoundKey.IsValid() ? *BoundKey.ToString() : TEXT("(none)"));
	}
}

void UFLClient::OpenPanel()
{
	APlayerController* Controller = GetLocalController();
	if (!Controller)
	{
		return;
	}
	bWatchingWindow = false;
	if (!Panel)
	{
		Panel = CreateWidget<UFLPanelWidget>(Controller, UFLPanelWidget::StaticClass());
		if (!Panel)
		{
			return;
		}
	}
	TSharedRef<FFLSnapshot> Snapshot = MakeShared<FFLSnapshot>();
	const APawn* Pawn = Controller->GetPawn();
	FFLCatalog::Build(GetWorld(), Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector, *Snapshot);
	Panel->Open(Snapshot, BoundKey);
}

void UFLClient::ClosePanel()
{
	if (Panel && Panel->IsOpen())
	{
		Panel->Close();
		// If it was closed with the panel key, that key is still held: wait for its release before opening again.
		bKeyWasDown = true;
	}
}

void UFLClient::RefreshPanel()
{
	if (!IsPanelOpen())
	{
		return;
	}
	APlayerController* Controller = GetLocalController();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	TSharedRef<FFLSnapshot> Snapshot = MakeShared<FFLSnapshot>();
	FFLCatalog::Build(GetWorld(), Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector, *Snapshot);
	Panel->SetSnapshot(Snapshot);
}

void UFLClient::OpenBuildingWindow(AFGBuildable* Building)
{
	APlayerController* Controller = GetLocalController();
	if (!Controller || !IsValid(Building))
	{
		return;
	}
	ClosePanel();
	if (FFLActions::OpenWindow(Controller, Building))
	{
		bWatchingWindow = true;
		bWindowSeen = false;
		WatchStartTime = GetWorld()->GetRealTimeSeconds();
	}
}

bool UFLClient::GetReturnToPanel()
{
	bool bReturn = true;
	if (GConfig)
	{
		GConfig->GetBool(ConfigSection, TEXT("ReturnToPanel"), bReturn, GGameUserSettingsIni);
	}
	return bReturn;
}

void UFLClient::SetReturnToPanel(bool bReturn)
{
	if (GConfig)
	{
		GConfig->SetBool(ConfigSection, TEXT("ReturnToPanel"), bReturn, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}
