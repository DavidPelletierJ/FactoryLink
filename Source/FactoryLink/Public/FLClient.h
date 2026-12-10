#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "FLClient.generated.h"

class AFGBuildable;
class APlayerController;
class UFLPanelWidget;
class UInputAction;

/**
 * The local player's side of the mod: watches the panel key and opens or closes the panel. Its tick only checks one
 * key; everything else happens while the panel is open. Not created on dedicated servers.
 */
UCLASS()
class FACTORYLINK_API UFLClient : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	static UFLClient* Get(const UWorld* World);

	/** Opens the panel a moment from now (after the chat box has closed and handed input back). */
	static void OpenPanelSoon(UWorld* World);

	void OpenPanel();
	void ClosePanel();
	bool IsPanelOpen() const;

	/** Closes the panel and opens the building's own window. The panel comes back when that window closes. */
	void OpenBuildingWindow(AFGBuildable* Building);

	/** Builds the list again (Refresh button). */
	void RefreshPanel();

	/** Whether the panel comes back after a building's window is closed. Saved in the game's user settings. */
	static bool GetReturnToPanel();
	static void SetReturnToPanel(bool bReturn);

	APlayerController* GetLocalController() const;

private:
	void RefreshBoundKey(APlayerController* Controller);

	UPROPERTY(Transient)
	TObjectPtr<UFLPanelWidget> Panel;

	TWeakObjectPtr<const UInputAction> OpenAction;
	FKey BoundKey;
	double KeyCheckedTime = -1.0;
	bool bKeyWasDown = false;

	double OpenSoonTime = -1.0;

	/** Waiting for a building window opened from the panel to close again. */
	bool bWatchingWindow = false;
	bool bWindowSeen = false;
	double WatchStartTime = 0.0;
};
