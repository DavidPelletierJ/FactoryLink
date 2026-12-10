#pragma once

#include "CoreMinimal.h"
#include "FGSaveInterface.h"
#include "Subsystem/ModSubsystem.h"
#include "FLSubsystem.generated.h"

class AFGBuildable;

/** A name the players gave a building. */
USTRUCT()
struct FFLNameEntry
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TObjectPtr<AFGBuildable> Building = nullptr;

	UPROPERTY(SaveGame)
	FString Name;
};

DECLARE_MULTICAST_DELEGATE(FFLOnNamesChanged);

/**
 * The names players gave their buildings: saved with the game, and sent to everyone who joins. It only holds data;
 * nothing ticks.
 */
UCLASS()
class FACTORYLINK_API AFLSubsystem : public AModSubsystem, public IFGSaveInterface
{
	GENERATED_BODY()
public:
	AFLSubsystem();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Begin IFGSaveInterface
	virtual void PreSaveGame_Implementation(int32 SaveVersion, int32 GameVersion) override;
	virtual void PostSaveGame_Implementation(int32 SaveVersion, int32 GameVersion) override {}
	virtual void PreLoadGame_Implementation(int32 SaveVersion, int32 GameVersion) override {}
	virtual void PostLoadGame_Implementation(int32 SaveVersion, int32 GameVersion) override;
	virtual void GatherDependencies_Implementation(TArray<UObject*>& out_dependentObjects) override {}
	virtual bool NeedTransform_Implementation() override { return false; }
	virtual bool ShouldSave_Implementation() const override { return true; }
	// End IFGSaveInterface

	/** This world's copy, or null before it was spawned (server) or reached this machine (client). */
	static AFLSubsystem* Get(const UWorld* World);

	/** The name given to this building, or an empty string. */
	FString FindName(const AFGBuildable* Building) const;

	/** Server: names a building (an empty name removes it). */
	void SetName(AFGBuildable* Building, const FString& Name);

	/** Called on every machine when a name was added, changed or removed. */
	FFLOnNamesChanged OnNamesChanged;

	static constexpr int32 MaxNameLength = 48;

private:
	UFUNCTION()
	void OnRep_Names();

	void RebuildLookup() const;

	UPROPERTY(SaveGame, ReplicatedUsing = OnRep_Names)
	TArray<FFLNameEntry> Names;

	/** Building -> index into Names, rebuilt when Names changes. */
	mutable TMap<TWeakObjectPtr<AFGBuildable>, int32> Lookup;
	mutable bool bLookupDirty = true;
};
